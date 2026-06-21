# DS1307 Real-Time Clock Interface via I2C0

## Description

This project interfaces the **DS1307** I2C real-time clock with the TM4C1294NCPDT microcontroller using **I2C0**, fully interrupt-driven. A **single interrupt service routine** handles both operations supported by this project:

- **Writing** the date/time to the DS1307 (setting the clock)
- **Reading** the date/time back from the DS1307

The same ISR is shared because both operations follow the same I2C transaction lifecycle on this controller: the **I2C0 Master Raw Interrupt Status (RIS)** flag signals that a master operation has completed, and the **STOP condition** marks the end of the transfer. The ISR inspects the current transaction state (read vs. write, and which byte/register is being transferred) to decide what to do next — whether to continue clocking out the next byte of the date/time buffer, or to finish the transaction and make the freshly read values available to the rest of the program.

## Hardware

- **Microcontroller:** TM4C1294NCPDT (Tiva C Series)
- **Board:** *(e.g. EK-TM4C1294XL LaunchPad, or your custom board)*
- **RTC:** DS1307 (I2C, fixed 7-bit address `0x68`)

### Pin mapping

| Signal | TM4C1294 Pin | Function |
|---|---|---|
| SCL | **PB2** | I2C0SCL |
| SDA | **PB3** | I2C0SDA |

> Both lines require external pull-up resistors (typically 4.7 kΩ to VCC) since I2C is an open-drain bus — this applies on the TM4C side as well as on the DS1307 module.

### DS1307 register map (per the DS1307 datasheet)

The DS1307 exposes its clock/calendar and control registers starting at address `0x00`, accessed sequentially after the device address and a register pointer byte:

| Address | Register | Notes |
|---|---|---|
| `0x00` | Seconds | Bit 7 = **CH** (Clock Halt) — must be cleared to `0` to start the oscillator |
| `0x01` | Minutes | |
| `0x02` | Hours | Bit 6 selects 12h/24h mode |
| `0x03` | Day (day of week) | 1–7 |
| `0x04` | Date (day of month) | 1–31 |
| `0x05` | Month | 1–12 |
| `0x06` | Year | 00–99 (offset from 2000) |
| `0x07` | Control register | SQW/OUT pin control (not used by this project unless noted otherwise) |

## Requirements

- **Code Composer Studio (CCS)**
  Download from [TI Code Composer Studio](https://www.ti.com/tool/CCSTUDIO).

- **TivaWare for C Series (TI's peripheral SDK)**
  This project points to TivaWare manually rather than relying on the auto-detected `${COM_TI_TIVAWARE_INSTALL_DIR}` CCS variable:

  1. Download/install **TivaWare for C Series** ([TI TivaWare product page](https://www.ti.com/tool/SW-TM4C)).
  2. In CCS, open your project's **Properties**.
  3. Go to **Build → ARM Compiler → Include Options**, and add the path to TivaWare's `inc` (and `driverlib`, if used) folder, e.g.:
     ```
     C:\ti\TivaWare_C_Series-2.2.0.295
     ```
  4. Go to **Build → ARM Linker → File Search Path**, and add the same TivaWare root folder.
  5. Rebuild the project.

  > Adjust the path to match wherever you installed TivaWare on your machine — the example above uses a Windows path.

## Cloning and importing the project

1. Clone the repository:
   ```bash
   git clone <repo-url>
   ```

2. In CCS: `Project` → `Import CCS Projects...`

3. Browse to the cloned folder, select the project, click `Finish`.

4. Configure the TivaWare paths as described above (**Include Options** and **File Search Path**).

5. Right-click the project → `Build Project`.

## Flashing / Debugging

1. Connect your board via USB, and wire the DS1307 module to PB2 (SCL) and PB3 (SDA), plus VCC/GND.
2. Right-click the project → `Debug As` → `Code Composer Studio Debug Session`.
3. This builds (if needed), flashes the binary, and opens a debug session.

## Project structure

```
.
├── main.c                        # Entry point / peripheral init
├── tm4c1294ncpdt.cmd              # Linker command file
├── tm4c1294ncpdt_startup_ccs.c    # Startup code / interrupt vector table
├── targetConfigs/                 # Debugger configuration (.ccxml)
├── .project / .cproject           # CCS project metadata
└── README.md
```

## Notes

- `Debug/` and `Release/` folders are not version-controlled (see `.gitignore`); they are regenerated automatically on build.
