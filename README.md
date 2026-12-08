# ⏱️💾 Multi-Bus RTOS Telemetry, W25Q Flash & microSD Logger — Atmel SAM D20 Xplained Pro (`ATSAMD20J18`)

**Author:** AVKROBOTICS  
**Location:** Kyiv, Ukraine (2026)  
**Platform:** Microchip (Atmel) **SAM D20 Xplained Pro** (**`ATSAMD20J18`**, ARM Cortex-M0+ @ 48 MHz, 256 KB Flash, 32 KB SRAM, **FreeRTOS v7.4.2**, **ASF3**, **FatFs**)

---


## 📸 Hardware Setup & Pinout Overview

| Atmel SAM D20 Xplained Pro + OLED1 (`EXT3`) + IO1 (`EXT1`) | Hardware Bus Pinout & FreeRTOS Memory Map (SVG) |
| :---: | :---: |
| ![SAM D20 Xplained Pro Hardware Stack](docs/samd20_xplained_setup.png) | ![ATSAMD20J18 Pinout and Memory SVG](docs/hardware_pinout.png) |

---

## 📖 Project Overview

This embedded RTOS project transforms the **Atmel SAM D20 Xplained Pro** evaluation platform into a multi-tasking **real-time clock (RTC), digital temperature (`AT30TSE752A`) & ambient light monitor, animated OLED UI console, and dual-storage data logger** (external **Winbond W25Q** SPI NOR Flash + **FAT32 microSD** card) running under **FreeRTOS v7.4.2**.

### 🎯 Key Capabilities
1. **Hardware Boot Diagnostics (`main.c`, `flash_test.c`, `sd_diag.c`):**
   * Verifies the `128×32` SSD1306 OLED screen (`"OLED SCREEN: OK"`), executes a 6-step JEDEC ID / erase / write / verify diagnostic on the **Winbond W25Q** SPI Flash (`0xEF`), and runs a 5-stage **FatFs microSD** mount and write test (`"LOG"`) with graceful fallback (`"SD SKIP -> START OS"`) when no SD card is inserted.
2. **4-Task Preemptive FreeRTOS Architecture (`task_app.c` & `main.c`):**
   * **`vButtonScanTask` (Priority 3):** Polls tactile buttons `BUTTON 1`–`3` at `20 ms` intervals with falling-edge detection and posts events to `xButtonQueue`.
   * **`vSensorClockTask` (Priority 2):** Wakes deterministically every `1000 ms` (`vTaskDelayUntil`) to advance the calendar clock (`soft_clock_tick`) and sample the **`AT30TSE752A`** I2C temperature sensor (`0.0625 °C` resolution).
   * **`vOledTask` (Priority 1, ~33 FPS):** Drives a 5-state interactive UI state machine protected by `xBufferMutex` (`SCREEN_CLOCK` → `SCREEN_MENU` → `SCREEN_TEMPERATURE` → `SCREEN_ANIMATION` with a `22×13` pixel aircraft & 12 rising squares → `SCREEN_LOGS` interactive W25Q Flash record browser).
   * **`vSdLogTask` (Priority 1):** Appends semicolon-delimited CSV telemetry records (`HH:MM:SS;DD/MM/YYYY;T.t`) to the FAT32 microSD card every 60 seconds via `log_data_to_sd()`.

---

## 🧩 ASF3 Wizard Modules (Lightweight Repo Setup)

To keep the repository lightweight (~200 KB instead of 5+ MB), the auto-generated `src/ASF/` folder is excluded while all hardware configuration headers remain preserved in `src/config/`.

### Selected ASF3 Modules (`asf.h`)
* **Generic board support** (`SAM D20 Xplained Pro`) & **SYSTEM** (`Clock`, `GCLK`, `Pinmux`, `Interrupt`, `Power`, `Reset`)
* **PORT** (`GPIO Pin Control`) & **IOPORT** (`General purpose I/O service`)
* **SERCOM I2C** (`Master Mode`, Callback APIs) — `AT30TSE752A` temperature sensor (`SERCOM2`)
* **SERCOM SPI** (`Master Mode`, Callback & Vectored I/O) — OLED1 + microSD (`SERCOM0`) & W25Q Flash (`SERCOM1`)
* **ADC** (`Analog-to-Digital Converter`, Callback APIs) — Ambient light sensor (`PA03`)
* **RTC** (`Real Time Counter in Calendar Mode`) & **Delay routines**
* **SD/MMC stack on SPI interface** & **FatFS file system** + **Memory Control Access Interface**
* **SSD1306 OLED controller** + **GFX Monochrome** (`Graphic Library`, `Menu System`, `Spin control`, `System Font`)
* **FreeRTOS** (`Kernel 7.4.2`)

### How to Restore `src/ASF/` in Microchip / Atmel Studio
1. Open `*.atsln` in **Microchip Studio** (or **Atmel Studio 7**).
2. Open **Project → ASF Wizard**, verify the modules listed above, and click **Apply** (keeps existing `src/config/` files intact).
3. Press **`F7`** to build the project.

---
## 📊 System Architecture & UI State Machine Diagrams

### 1. Multi-Bus Hardware & FreeRTOS Architecture

```mermaid
flowchart TB
    subgraph HW["Hardware Layer (ATSAMD20J18 @ 48 MHz)"]
        direction LR
        SERCOM0["SERCOM0 (SPI_0, 4 MHz)<br/>EXT1 / EXT3"]
        SERCOM1["SERCOM1 (SPI_1)<br/>EXT2 (PA16..PA19)"]
        SERCOM2["SERCOM2 (I2C Master 0x4F)<br/>EXT1 (PA08, PA09)"]
        PORT["PORT GPIO (Pull-Up)<br/>PA28, PA02, PA03"]
        ADC["12-bit ADC (PA03)<br/>IO1 Light Sensor"]
    end

    subgraph EXT["External Xplained Pro Modules"]
        OLED["OLED1 128x32 (SSD1306)"]
        SD["microSD Card (FatFs)"]
        W25["Winbond W25Q SPI Flash"]
        TEMP["AT30TSE752A Temp Sensor"]
        BTNS["BUTTON 1, 2, 3"]
    end

    subgraph RTOS["FreeRTOS v7.4.2 Kernel (25 KB / 32 KB SRAM)"]
        T_BTN["vButtonScanTask (Prio 3, 20 ms)"]
        T_CLK["vSensorClockTask (Prio 2, 1000 ms)"]
        T_OLED["vOledTask (Prio 1, 30 ms / 33 FPS)"]
        T_SD["vSdLogTask (Prio 1, 60 sec)"]

        Q_BTN[["xButtonQueue (5 items)"]]
        M_BUF(["xBufferMutex"])
        M_SPI(["xSPIMutex"])
        FB["my_framebuffer[512]"]
    end

    BTNS --> PORT --> T_BTN --> Q_BTN --> T_OLED
    TEMP <--> SERCOM2 <--> T_CLK
    T_CLK -- "current_time & global_temp_cel" --> T_OLED
    T_OLED <--> M_BUF
    T_OLED --> FB --> SERCOM0 --> OLED
    T_OLED <-- "logger_read_by_index()" --> M_SPI <--> SERCOM1 <--> W25
    T_SD <--> M_BUF
    T_SD <--> SERCOM0 <--> SD
```

### 2. `vOledTask` Display & Interactive Log Viewer State Machine (`task_app.c`)

```mermaid
stateDiagram-v2
    [*] --> SCREEN_CLOCK
    SCREEN_CLOCK --> SCREEN_MENU : 5.0 sec elapsed
    SCREEN_MENU --> SCREEN_TEMPERATURE : 2.0 sec elapsed
    SCREEN_TEMPERATURE --> SCREEN_ANIMATION : 2.0 sec elapsed
    SCREEN_ANIMATION --> SCREEN_LOGS : Aircraft & 12 Squares Complete
    SCREEN_LOGS --> SCREEN_LOGS : BTN 1 (Next Record) / BTN 2 (Prev Record)
    SCREEN_LOGS --> SCREEN_CLOCK : BTN 3 (Exit to Auto-Cycle)
```

---

## 📂 Project File Architecture & Technical Highlights

```text
SAMD20_RTOS_Logger/
├── docs/
│   ├── samd20_xplained_setup.png   # Assembled SAM D20 + OLED1 + IO1 hardware stack photo
│   └── hardware_pinout.svg         # Vector SVG pinout & FreeRTOS memory footprint chart
├── src/
│   ├── main.c                      # System init, boot diagnostics, mutex creation & RTOS start
│   ├── main.h                      # FreeRTOS v7.4.2 type compatibility, screen states & globals
│   ├── task_app.c / .h             # vOledTask (33 FPS UI), vSensorClockTask & vButtonScanTask
│   ├── peripherals.c / .h          # GCLK_GENERATOR_0 routing & SERCOM0 / SERCOM1 / SERCOM2 setup
│   ├── w25_flash.c / .h            # Winbond W25Q SPI NOR Flash driver with RTOS mutex (xSPIMutex)
│   ├── logger.c / .h               # 32-byte aligned ring-buffer logger (256 KB, 4 KB sector erase)
│   ├── flash_test.c / .h           # 6-step W25Q Flash JEDEC ID, erase, write & byte verification
│   ├── sd_diag.c / .h              # 5-stage FatFs SD card boot diagnostic & CSV append logger
│   ├── temper.c / .h               # AT30TSE752A I2C temperature sensor driver (0x4F, reg 0x00)
│   ├── light.c / .h                # 12-bit ADC ambient light sensor driver on PA03 (0..100%)
│   └── config/
│       └── conf_sd_mmc.h           # SPI SD/MMC configuration & PA05 Card Detect override
├── asf.h                           # Atmel Software Framework (ASF3) driver umbrella header
└── README.md                       # Project documentation
```

### Key Engineering Decisions
* **Wear-Leveled W25Q Ring Buffer (`logger.c`):** Stores fixed **32-byte `log_record_t` structs** (`timestamp`, `float temperature`, `status_flags`, `22-byte padding`) so exactly 8 records fit per 256-byte Flash page and 128 records per 4096-byte erase sector. On boot, `find_next_write_address()` scans 4-byte timestamps for the first erased `0xFFFFFFFF` slot to resume logging seamlessly across power cycles.
* **Thread-Safe SPI & Framebuffer Arbitration:** Uses `xBufferMutex` to synchronize `my_framebuffer` (`512` bytes) rendering and page-by-page SPI transfers (`refresh_display()`), while `xSPIMutex` in `w25_flash.c` guards W25Q Flash transactions once `xTaskGetSchedulerState() == taskSCHEDULER_RUNNING`.
* **SAM D20 Internal Pull-Up Activation:** Explicitly calls `port_pin_set_output_level(pin, true)` after configuring `PORT_PIN_PULL_UP` so the SAM D20 `PORT` peripheral physically enables internal pull-up resistors on `PA28`, `PA02`, and `PA03`.

---

## 🔧 Build & Flash Instructions (Microchip / Atmel Studio)

1. Open the solution in **Microchip Studio** (or **Atmel Studio 7**).
2. Connect the **SAM D20 Xplained Pro** via the **EDBG USB** port (or external **Atmel-ICE**).
3. Press **`F7`** to compile the firmware (`7.7%` Flash / `76.5%` SRAM).
4. Press **`Ctrl + F5`** (Start Without Debugging) or **`Alt + F5`** (Start Debugging and Break) to flash the `ATSAMD20J18`.

---

## 📜 License & Credits

Developed by **AVKROBOTICS** — Kyiv, Ukraine, 2026.
