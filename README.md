# b9-vent-gauge (Lilygo T-Display-S3-Long E85 Gauge)

An open-source, independent DIY **single-page** E85 Ethanol Content & Fuel Temperature vent gauge for B9 platforms (Audi B9 S4 / S5 / RS5 3.0T & 2.9T) using a **Lilygo T-Display-S3-Long** (640×180 QSPI touchscreen) and a Continental/GM-style 3-pin flex fuel sensor. *(Not affiliated with P3 Gauges or AUDI AG.)*

![Installed E85 Gauge Main Screen](photos/mainScreen.jpg)

## Photos

| Boot Splash (5s) | Main Gauge Screen | Engine Bay Sensor Install |
|---|---|---|
| ![Audi Sport Splash Screen](photos/splashScreen.jpg) | ![Main Screen](photos/mainScreen.jpg) | ![GM Ethanol Sensor Install](photos/ethenalSensor.jpg) |

## Features

- **Stable v1.0** — running in-car for **~2.5 years** (started April 2024)
- **5-second `AudiSport` splash screen** on boot *(optional — easily disabled by commenting out `drawSplash();` or swapped with your own bitmap; Audi / Audi Sport logos are trademarks of Audi AG and are not covered by the MIT License)*
- **Single-page live readout** (no extra menus or pages):
  - Large **Ethanol Content** (`E__%`, `eINIT`, `E BAD`, `invld`) in `Hemi90` font
  - Large **Fuel Temperature** (`°F`) in `Hemi90` font
  - Color-coded **horizontal gradient bar graphs** with 1/4, 1/2, and 3/4 tick marks
- **Touchscreen brightness toggle** (right-hand strip, borderless ring icon): tap to toggle **Night (`11`) ↔ Day (`255`)** *(planned: replace/override via Audi LIN-bus or CAN-bus dimmer signal)*
- Screen refreshes automatically every **2 seconds** (brightness button updates immediately)
- Defaults locked to **°F** and **raw unscaled ethanol**

---

## Wiring Schematic

![Wiring Schematic](docs/wiring_schematic.svg)

- **Printable vector schematic:** [docs/wiring_schematic.svg](docs/wiring_schematic.svg) (open in any browser and press `Ctrl+P` → **Landscape**, US Letter)
- **Original hand-drawn reference photo:** [PXL_20240329_211258824.MP.jpg](PXL_20240329_211258824.MP.jpg)

### Electrical Connections

| From | To | Wire / Component | Notes |
|---|---|---|---|
| Fuse box switched **+12V (IGN)** | Distribution junction | `F1`: Add-a-Fuse (2A–5A) | Switched ignition so the gauge powers off with the car |
| +12V junction | DC-to-DC Buck **12V IN (+)** | 18–22 AWG red | Regulates 12V down to 5V USB |
| +12V junction | E85 Sensor **Pin A — Red (+12V)** | 18–22 AWG red | OEM GM pigtails may use pink instead of red; verify molded `A/B/C` |
| DC-to-DC Buck **GND IN (−)** | Vehicle **Chassis GND** | 18–22 AWG black | Clean ground point |
| E85 Sensor **Pin B — Black (GND)** | Vehicle **Chassis GND** | 18–22 AWG black | Common ground with converter |
| DC-to-DC Buck **5V USB-C OUT** | Lilygo **USB-C** | USB-C cable | Powers board & display |
| Lilygo **3.3V OUT** | E85 **Signal** / **GPIO8** | `R1`: **560 Ω** (1/4 W) pull-up | Sketched as `550/560 Ω`; pulls open-collector signal to 3.3V (~5.9 mA) |
| E85 Sensor **Pin C — White (SIGNAL)** | Lilygo **GPIO8** (`PIN 8`) | White / blue 20–22 AWG | 50–150 Hz frequency + 1–5 ms pulse width |

> [!TIP]
> **GM/Continental 3-pin sensor pigtail colors:** **A = Red** *(or Pink)* **(+12V)**, **B = Black (GND)**, **C = White (Signal)**. Always double-check the molded `A / B / C` letters on your connector housing in case an aftermarket pigtail uses different wire colors.

> [!CAUTION]
> **Never feed +12V directly into ESP32-S3 GPIO pins.** `GPIO8` is 3.3V logic max. Only connect the open-collector sensor signal pulled up to the board's **3.3V** pin through `R1`.

> [!NOTE]
> On the Lilygo T-Display-S3-Long PCB, `GPIO8` is also defined as `PIN_BAT_VOLT` (battery voltage divider). That divider is unused in this build because the board is powered via 5V USB-C, and using a stiffer pull-up (`560 Ω`) ensures clean square-wave edges.

---

## Parts List (BOM)

*Disclosure: Some links below are affiliate links. As an Amazon Associate I earn from qualifying purchases.*

| Qty | Part | Spec / Notes | Link |
|---:|---|---|---|
| 1 | **Lilygo T-Display-S3-Long** | ESP32-S3, 16MB Flash, 8MB OPI PSRAM, AXS15231B 640×180 touch QSPI display | [Amazon]([https://lilygo.cc/en-us/products/t-display-s3-long](https://link.amazon/B0c2yHIrU)) |
| 1 | **E85 Flex Fuel Sensor** | Continental / GM 3-pin style (50–150 Hz ethanol, 1–5 ms temp) | [Amazon](https://link.amazon/B0gOkS89I) |
| 1 | **GM Sensor Connector (3-Pin Pigtail)** | Delphi GT 150 3-way pigtail: `A` Red (+12V), `B` Black (GND), `C` White (Signal) | [Amazon](https://link.amazon/B0fcPCKeJ) |
| 1 | **Straight Fuel Line Connector** | Quick-disconnect fuel line fitting for sensor | [Amazon](https://link.amazon/B0jfBpaS5) |
| 1 | **90° Fuel Line Connector** | Angled quick-disconnect fuel line fitting for tight routing | [Amazon](https://link.amazon/B069TeAmq) |
| — | **Oetiker Clamps** | Stepless ear clamps for fuel hose connections | [Amazon](https://link.amazon/B0hhXEnGP) |
| 1 | **12V-to-5V DC-DC Buck Converter** | Automotive step-down module with **USB-C output**, rated ≥ 2A continuous (3A preferred) | [Amazon](https://link.amazon/B08wmqciG) |
| 1 | **Add-a-Fuse Tap Kit** | Matches your vehicle's fuse box (Mini / Low-Profile Mini / ATC) + **2A–5A fuse** | [Amazon](https://link.amazon/B04SyCmlM) |
| 1 | **Pull-up Resistor (`R1`)** | **560 Ω, 1/4 W** from resistor kit (sketched as 550/560 Ω; 1 kΩ–4.7 kΩ also works if `GPIO8` isn't loaded) | [Amazon](https://link.amazon/B0hDJoDAz) |
| 1 | **Short USB-C Power Cable** | Straight flexible or flat-ribbon USB-C cable (port exits straight out the back inside the vent pod) | — |
| — | **20 AWG 3-Conductor Wire** | Primary sensor harness run (red / black / white or shielded 3-core) | [Amazon](https://link.amazon/B0gOPe8oH) |
| — | **Tesa Tape** | Automotive harness cloth tape for wrapping interior/engine-bay loom | [Amazon](https://link.amazon/B0jhPkFBM) |
| — | **Expandable Braided Sleeving (Black)** | Protective abrasion sleeve over the harness | [Amazon](https://link.amazon/B0flIroDV) |
| — | **Heat Shrink Butt Connectors** | Weatherproof crimp splices for wiring connections | [Amazon](https://link.amazon/B0dMTLLMZ) |
| — | **Ring Terminal(s) & Heat-Shrink Tubing** | For chassis GND connection and sealing solder/crimp joints | — |
| 1 | **30-Pin Header Cable** | Breakout cable for the T-Display-S3-Long expansion header (`3.3V`, `GND`, `GPIO8`) | [Amazon](https://link.amazon/B09hWE7mP) |
| 1 | **Mounting Enclosure / Bracket** | Required for full install — 3D-printed left-hand vent pod ([`3d Files/LeftHandVent v17.step`](3d%20Files/LeftHandVent%20v17.step)) | — |
| 1 | **PETG Black 3D Print Filament** | Heat-resistant filament for printing the enclosure (avoid PLA for car interiors) | [Amazon](https://link.amazon/B0bSxssKJ) |

*Note: No extra fuel hose is required — the straight and 90° quick-disconnect fittings tap the sensor directly into the existing return fuel line.*

### Tools Needed

| Tool | Purpose | Link |
|---|---|---|
| **Knipex Ear Clamp Pliers (German made)** | Properly crimping Oetiker stepless ear clamps on the fuel line fittings | [Amazon](https://link.amazon/B0bURxyHJ) |
| **Wire Stripper / Crimper** | Stripping 20 AWG wire and crimping heat-shrink butt connectors & ring terminals | — |
| **Heat Gun** | Sealing heat-shrink butt connectors and tubing | — |
| **Multimeter** | Verifying switched +12V fuse tap, chassis ground, and 3.3V/5V rails before first power-up | — |
| **Soldering Iron & Solder** *(optional)* | Soldering `R1` pull-up resistor between `3.3V` and `GPIO8` (and header taps) | — |
| **Fuel Line Disconnect / Hose Cutter** | Cleanly separating/tapping into the existing return fuel line | — |
| **USB-C Data Cable** | Flashing firmware from your PC to the Lilygo T-Display-S3-Long | — |
| **Plastic Trim Removal Tools & Socket Set** | Removing dash/vent trim and accessing the fuse box & chassis ground | — |

### Installation Reference

- **[Third-Party P3 Gauge & GM Ethanol Sensor Install Video (YouTube)](https://www.youtube.com/watch?v=jhhMuyeOeE8&t=571s)** — Unrelated commercial-gauge video shared strictly as a physical reference for tapping the GM flex-fuel sensor into the fuel line and routing the harness into the cabin.

---

## Signal & Display Reference

### Sensor Scaling
- **Ethanol Content:** `50 Hz = E0%`, `150 Hz = E100%` (`ethanol = (1000000 / pulse_time) - 50`)
- **Fuel Temperature (°F):** `1 ms (1000 µs) = -40°F`, `5 ms (5000 µs) = 257°F` (`map(pulse_width, 1000, 5000, -40, 257)`)

### Readout & Bar Color Bands

| Ethanol Range | Display Text | Color |
|---|---|---|
| `0 – 20%` | `E__%` | White |
| `21 – 59%` | `E__%` | Red |
| `60 – 100%` | `E__%` | Green |
| `101 – 150%` (first 10s) | `eINIT` | White |
| `101 – 150%` (after 10s) | `E BAD` | Purple |
| Outside `0 – 150%` | `invld` | Blue |

| Fuel Temp (°F) | Color |
|---|---|
| `-40 – 32°F` | Blue |
| `33 – 150°F` | Green |
| `151 – 257°F` | Red |
| Outside range | White |

*(The Ethanol bar graph maps `0–85%` across the bar width and clamps out-of-range values inside the border; the Fuel Temp bar maps `-40°F–257°F`.)*

---

## How to Compile & Upload

### Required Toolchain & Libraries
- **ESP32 Arduino Core:** `2.0.17` *(note: ESP32 core 3.x has breaking changes for older driver code — stick with `2.0.17`)*
- **TFT_eSPI:** `2.5.34` (in `Documents/Arduino/libraries/TFT_eSPI`)
- Built-in ESP32 libraries: `SPI`, `FS`, `SPIFFS`, `Wire`

### Board Settings (exact values from `E85Gaugev2/.vscode/arduino.json`)

| Setting | Value |
|---|---|
| Board | **ESP32S3 Dev Module** (`esp32:esp32:esp32s3`) |
| USB CDC On Boot | **Enabled** (`cdc`) |
| CPU Frequency | **240MHz (WiFi)** |
| Flash Mode | **QIO 80MHz** (`qio`) |
| Flash Size | **16MB (128Mb)** (`16M`) |
| Partition Scheme | **16M Flash (3MB APP/9.9MB FATFS)** (`app3M_fat9M_16MB`) |
| PSRAM | **OPI PSRAM** (`opi`) |
| Upload Speed | **921600** |
| Port | **`COM5`** *(check Windows Device Manager for your current COM port)* |

### Option 1: VS Code (Arduino Extension)
1. Open [E85Gaugev2/E85Gaugev2.code-workspace](E85Gaugev2/E85Gaugev2.code-workspace) in VS Code.
2. Confirm the port in the bottom status bar (or edit `port` in [E85Gaugev2/.vscode/arduino.json](E85Gaugev2/.vscode/arduino.json)).
3. Run **Arduino: Verify** (compile) and **Arduino: Upload**.

### Option 2: Arduino IDE
1. Open [E85Gaugev2/E85Gaugev2.ino](E85Gaugev2/E85Gaugev2.ino) in Arduino IDE.
2. Select every board setting listed in the table above under **Tools**.
3. Pick your COM port and click **Verify** → **Upload**.

### Option 3: `arduino-cli` (Command Line)
```powershell
# Compile
arduino-cli compile `
  --fqbn "esp32:esp32:esp32s3:JTAGAdapter=default,PSRAM=opi,FlashMode=qio,FlashSize=16M,LoopCore=1,EventsCore=1,USBMode=hwcdc,CDCOnBoot=cdc,MSCOnBoot=default,DFUOnBoot=default,UploadMode=default,PartitionScheme=app3M_fat9M_16MB,CPUFreq=240,UploadSpeed=921600,DebugLevel=none,EraseFlash=none" `
  --build-path ".\build" `
  --libraries "$env:USERPROFILE\Documents\Arduino\libraries" `
  ".\E85Gaugev2"

# Upload (replace COM5 with your board's port)
arduino-cli upload `
  -p COM5 `
  --fqbn "esp32:esp32:esp32s3:JTAGAdapter=default,PSRAM=opi,FlashMode=qio,FlashSize=16M,LoopCore=1,EventsCore=1,USBMode=hwcdc,CDCOnBoot=cdc,MSCOnBoot=default,DFUOnBoot=default,UploadMode=default,PartitionScheme=app3M_fat9M_16MB,CPUFreq=240,UploadSpeed=921600,DebugLevel=none,EraseFlash=none" `
  --input-dir ".\build" `
  ".\E85Gaugev2"
```

---

## Troubleshooting & Notes

- **Harmless compiler note:** `Wire.requestFrom` prints a C++ overload candidate note on ESP32 core `2.0.17`; it is safe to ignore.
- **Last verified build:** `2,072,761 bytes (65%)` flash, `22,372 bytes (6%)` RAM.
- **Upload won't start / COM port missing:** Hold **BOOT** (`GPIO0`), tap **RESET**, release **BOOT** to force ESP32-S3 download mode, then upload.
- **Stuck at `E0%` / `invld`:** Confirm the sensor has switched +12V, a solid chassis ground, and the `560 Ω` pull-up between **3.3V** and **GPIO8**.
- **Internal display pins** (already configured in [E85Gaugev2/pins_config.h](E85Gaugev2/pins_config.h)): QSPI `CS=12, SCK=17, D0=13, D1=18, D2=21, D3=14, RST=16`, Backlight `BL=1`, Touch `SDA=15, SCL=10, INT=11, RES=16`.

---

## Roadmap / Future Priorities

1. **LIN-bus Brightness Control:** Read the factory Audi dimmer signal over LIN-bus to automatically sync display brightness day and night (replacing the manual Night/Day touch toggle).
2. **CAN-bus Engine Parameters:** Connect to the vehicle CAN-bus to display live engine telemetry with custom selectable screens.

Contributions, forks, and pull requests are welcome!

---

## Credits

- Based on the Lilygo T-Display-S3-Long `TFT_eSPI` sprite-mode display driver and example code by **[nikthefix](https://github.com/nikthefix/Lilygo_Support_T_Display_S3_Long_TFT_eSPI_Volos-nikthefix)**.

---

## License

This project's code, schematic, and 3D model are open source under the [MIT License](LICENSE). Any included Audi / Audi Sport brand imagery in `Audi.h` is provided solely as an optional splash-screen example and remains the trademark/property of AUDI AG.
