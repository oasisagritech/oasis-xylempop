# XylemPop · Acoustic Drought & Cavitation Monitor

**Concept (TRL 2)** · Two-processor acoustic logger: software checked on synthetic data only ([checks and limits](SOFTWARE-EVIDENCE.md)). No physical build, real data or field trial yet.

Crops & Water · Plant Bio-Signals & Physiology · Concept

Stage: Concept (TRL 2). Literature basis, parts list and test protocol published; next milestone is a bench build.

A contact pickup counts short ultrasonic bursts in a branch during drying. The field test compares bursts with a sap flow index, soil water and independent measurements of hydraulic function.

[Project page](https://oasisagritech.org/products/xylempop/) · [Orchard study](https://oasisagritech.org/studies/orchard-plant-signals/)

## Measurement and evidence

Transpiration puts the water column under tension. Air entry and rapid tension release can generate elastic waves. Bark, shrinking wood and the clamp can also emit clicks. The pickup measures energy arriving through the branch. One burst cannot be assigned to one embolized vessel. The proposed test asks whether bursts lead visible wilt or measured stomatal closure by hours or days. [Acoustic emissions to measure drought-induced cavitation in plants](https://www.mdpi.com/2076-3417/6/3/71)

## Paired measurements

[StemPulse](https://github.com/oasisagritech/oasis-stempulse) supplies a relative sap flow index (thermal dissipation method) and its timestamps. [SalinityEye](https://github.com/oasisagritech/oasis-salinityeye) supplies extract or pore-water EC. Compare both with independently measured soil water to separate dehydration from osmotic stress. [Drumline](https://github.com/oasisagritech/oasis-drumline) records substrate vibration for identifying knocks and insect activity. Paired kit readings are covariates. Use the independent references below for validation.

## Parts and cost

Owner target / estimated from common parts, bench check pending. Target $65–110 USD. Itemized planning estimate $73 per node, excluding freight, tax, reference meters used only for validation and paired Oasis kits. Local quotes and component characterization are pending.

| Part | Spec/Model | Qty | Est. unit USD | Sourcing notes |
| --- | --- | --- | --- | --- |
| Logger | ESP32-S3 DevKitC-1 | 1 | 8 | Choose a board with the named pins exposed |
| Storage | 3.3 V SPI microSD socket and 16 GB FAT32 card | 1 | 5 | Use a non-level-shifting socket |
| Clock | DS3231 and matching backup cell | 1 | 3 | 3.3 V pull-ups; use a non-charging holder for a primary cell |
| Housing | Shaded gasketed box with glands, wire, connectors and passives | 1 | 5 | Local electrical supplier; check sealing after drilling |
| Power | Regulated 5 V USB battery pack and lead | 1 | 7 | Check run time and always-on output under the real load |
| Pickup | Contact PZT element with a supplier response curve through 200 kHz | 1 | 18 | Ultrasonic NDT or piezo supplier; a narrow 40 kHz resonator changes the measurement |
| Analog board | OPA4354 quad and OPA2354 dual with RC network and protection diodes | 1 | 12 | Small ICs on adapters; use a ground plane |
| Clamp | Padded spring clamp, coupling gel, shielded lead | 1 | 5 | Hardware and ultrasound suppliers |
| Sampler | Raspberry Pi Pico (RP2040) | 1 | 5 | Standard Pico |
| Weather board | 3.3 V BME280 | 1 | 5 | Check the humidity channel is present |

## Wiring

```
ESP32-S3 DevKitC-1      Connection
5V / GND                Regulated 5 V input / common return
3V3                     RTC and SD logic, I²C sensors
GPIO8 / GPIO9           SDA / SCL, 4.7 kΩ pull-ups to 3.3 V total
GPIO12 / 11 / 13 / 10   SD SCK / MOSI / MISO / CS
DS3231                  I²C 0x68, VBAT to backup cell
```

Pickup low → analog ground. Pickup high → 1 nF series → gain-stage + input, 8.2 kΩ from input to VM. Clamp input with low-capacitance diodes to supply rails. VM = buffered half of 3.3 V (two 10 kΩ). Gain stage − input: 1 kΩ to VM, 20 kΩ feedback. Follow with three unity-gain Sallen–Key low-pass sections referenced to VM. For each, signal → R → junction A → R → follower input B; capacitor C1 from A to follower output, C2 from B to VM. Use R=2.00 kΩ (1%) in all three, with C0G capacitors (C1,C2) = (549 pF, 511 pF), (750 pF, 375 pF), then (2.05 nF, 137 pF), built from parallel parts where needed. Nominal sixth-order Butterworth, 150 kHz corner. Source impedance and sensor capacitance move the high-pass corner; sweep the assembled chain. Bypass each IC with 100 nF. Filter output → 100 Ω → Pico GP26/ADC0. Pico GP0/TX → ESP GPIO16/RX, GP1/RX ← GPIO17/TX. Common ground, 5 V to Pico VSYS. BME280 at I²C 0x76 in a white ventilated shield.

Decouple each board locally with 100 nF and 10 µF. In saline conditions use sealed cable entries, drip loops and a shaded white outer shield. Rinse salt from the exterior with fresh water after disconnecting power. Keep exposed sensing surfaces and pressure ports clear of coating. Measure enclosure temperature and supply voltage at midday; suspend logging outside component ratings. Use the unit unplugged from mains during physiological measurements.

[Espressif ADC limits](https://docs.espressif.com/projects/esp-idf/en/release-v4.4/esp32s3/api-reference/peripherals/adc.html) · [RP2040 data sheet](https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf)

## Offline acquisition

Use the Arduino IDE with **esp32 by Espressif Systems 3.x**, board ESP32S3 Dev Module, and install RTClib with its Adafruit BusIO dependency, Adafruit BME280 Library and Adafruit Unified Sensor. Wire the named GPIOs and format the card FAT32. Open `firmware/xylempop/xylempop.ino` and upload. On the Pico, install the Earle Philhower arduino-pico core, select Raspberry Pi Pico and upload firmware/pickup/pickup.ino. The Pico's hardware-paced ADC captures 62,500 samples at 500 ksample/s per request; USB is unused in the field. A positive or negative excursion of 80 ADC counts starts a burst after 1 ms below threshold. Calibrate this fixed starting threshold before the study. Use 115200 baud on USB. During the first eight seconds after reset send the current UTC Unix time in seconds with newline from a synchronized local computer. On later starts the backup clock supplies UTC. A fresh numbered CSV file opens each boot. The first column is UTC milliseconds anchored to a clock tick and advanced with the monotonic timer. Compare against the same offline master before and after each deployment. Store node ID, run filename, plot, plant and clock offsets together. Join other kits by corrected UTC and plant ID. Read the SD card on a local computer. No Wi-Fi setup, account or subscription is needed.

One request per second yields 0.125 s nominal live time. Exclude rows marked rail or capture_lost. Keep missed seconds in the coverage denominator. For a measured acoustic rate divide total accepted events by total accepted samples/500000.

## Bench and field tests

1. Seat the pickup on a 15–30 mm woody branch with a thin gel film. Mark jaw position, measure clamping force on a scale and record diameter. Support the cable separately. Repeat on a dead branch and a blank clamp.

2. Inject 10-cycle packets at 10, 20, 40, 80, 125, 150, 200 and 460 kHz from a generator through a dummy piezo capacitance equal to the measured pickup. Scope the output. Reject the build if a 460 kHz input (which folds to 40 kHz) gives more than 1% of the equal-amplitude 40 kHz output. Sweep mechanically on a coupled block against a reference pickup as a separate test.

3. Inject 100 separated 40 kHz packets inside acquisition gates at twice threshold, and 100 empty gates. Require ≥95 packet detections and ≤1 false event in empty gates. Record actual live seconds. Repeat during SD writes, fan operation and cable taps.

4. Randomize six irrigated and six drying potted olives. Collect 24 h baseline then three days of drying with twice-daily water potential and porometer readings, hourly wilt scores and paired branch conductivity at endpoint. Rewater at the local rescue limit. Blind the scorer. Compare bursts per live minute against hydraulic loss and against dead-branch controls. Report time differences as intervals between visits. Reject a precursor claim if controls rise similarly or bursts follow closure.

## Known limitations

Coupling changes with growth. A threshold misses weak events and counts ringing twice if the holdoff is too short. Intermittent acquisition misses bursts during gaps. The nominal passband is about 20–150 kHz. Published grapevine work found many acoustic emissions near 200 kHz and higher, so part of the signal is outside this band.

## Repository contents

- `BOM.csv`: parts with planning prices in USD
- `hardware/wiring.md`: connections
- `firmware/`: starter sketches, compiled on GitHub at every change; the Pico program also runs on a virtual board; never run on hardware
- `protocol/validation.md`: bench and field tests, with pass criteria
- `sim/`: arithmetic model checks and a firmware type check (`python -m pytest -q sim`)
- `sample_data/schema.csv`: column header only; no observations exist

## What the design check found

The first draft of the filter (fourth order, 80 kHz, 250 kS/s) passed about 1.7% of a 220 kHz input, so it would have failed its own 1% alias test. It is now sixth order at 150 kHz sampled at 500 kS/s. `sim/model.py` computes both responses from the component values; real parts and layout still have to be swept on the bench.

## References

1. De Roo L, Vergeynst L, De Baerdemaeker N, Steppe K (2016). Acoustic Emissions to Measure Drought-Induced Cavitation in Plants. *Applied Sciences*. https://doi.org/10.3390/app6030071
2. Ponomarenko A, Vincent O, Pietriga A, Cochard H, Badel É, Marmottant P (2014). Ultrasonic emissions reveal individual cavitation bubbles in water-stressed wood. *Journal of The Royal Society Interface*. https://doi.org/10.1098/rsif.2014.0480
3. Nolf M, Beikircher B, Rosner S, Nolf A, Mayr S (2015). Xylem cavitation resistance can be estimated based on time‐dependent rate of acoustic emissions. *New Phytologist*. https://doi.org/10.1111/nph.13476
4. Lamacque L, Sabin F, Améglio T, Herbette S, Charrier G (2022). Detection of acoustic events in lavender for measuring xylem vulnerability to embolism and cellular damage. *Journal of Experimental Botany*. https://doi.org/10.1093/jxb/erac061
5. Oletic D, Rosner S, Zovko M, Bilas V (2020). Time-frequency features of grapevine’s xylem acoustic emissions for detection of drought stress. *Computers and Electronics in Agriculture*. https://doi.org/10.1016/j.compag.2020.105797

## Virtual board

The Pico program also runs, compiled and unchanged, on a [virtual Pico](sim/board) with modelled stem clicks. It keeps all 62,500 samples, counts five clicks as five, and reports an overloaded amplifier.

## Cite
Haddad H. (2026). XylemPop v0.3.0 [Software]. Oasis Agritech. https://doi.org/10.5281/zenodo.25200721

## Use of AI

Much of this repository (code, designs and documentation) was produced with generative AI tools, including Anthropic's Claude, OpenAI Codex and Google Gemini, under the direction of the author. Check anything here before you rely on it. See [AI-USE.md](.github/AI-USE.md) and [how generative AI was used](https://oasisagritech.org/pricing/#ai).

[`okh.toml`](okh.toml) lists where the parts list, build instructions and design files are, in the machine-readable Open Know-How format, so that open hardware search engines and reviewers (for example under DIN SPEC 3105) can find them.

## License

Software: MIT (`LICENSE`). Hardware design: CERN-OHL-P-2.0 (`LICENSE-HARDWARE.txt`). Documentation and data: CC BY 4.0 (`LICENSE-DOCS.txt`).

The [`LICENSES/`](LICENSES/) folder and [`REUSE.toml`](REUSE.toml) record which licence covers each file, in the machine-readable [REUSE](https://reuse.software/) format. Security problems: see [SECURITY.md](.github/SECURITY.md). Contributions: see [CONTRIBUTING.md](.github/CONTRIBUTING.md).

## 3D-printable parts

OpenSCAD source and STL files are in [`hardware/3d/`](hardware/3d/). [Turn them in 3D](https://oasisagritech.org/designs/xylempop/). CAD only: not yet sliced, printed or fit-checked.
