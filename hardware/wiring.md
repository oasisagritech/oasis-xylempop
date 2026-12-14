# Wiring and installation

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
