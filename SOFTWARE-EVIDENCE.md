# XylemPop · software checks

15 December 2026 · Stage: Concept (TRL 2). These are software checks on synthetic data, not a hardware or field result.

**Tested function** — Two-processor acoustic logger. All inputs are synthetic.

## Result

6 automated tests passed. The host ran the Pico and ESP sketches together. Three artificial spikes formed two events. Clipping and FIFO loss produced distinct flags. The desktop build runs the actual setup and loop functions with synthetic peripheral responses and a virtual clock. Hardware throughput, analog behavior and board toolchain compatibility remain unverified.

## Repeat the run

Run from this project directory using Python 3.13 and pytest. Use NumPy for sensor models and signal simulations, Pillow for AquaGreen, Node.js for browser parity and Drumline, and a C++17 compiler for firmware replay. The combined package includes the tested versions.

```
python -m pytest -q
python sim/host/replay.py synthetic
```

## Evidence still needed

Measure actual sampling rate, coupling, filter response and blocked time.

Base revision before this release: [9f7271c2ee](https://github.com/oasisagritech/oasis-xylempop/commit/9f7271c2ee8ccdcd059682e90798a6398dc6679d). See [test log](software-evidence/run.txt).
