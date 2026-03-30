# PianoHammer *(draft)*

A standalone audio processing application (C++ / Qt5 / CMake) that applies physically-modelled piano hammer dynamics to any audio file.

> **Status:** functional draft — builds and runs, some features under development.

---

## What it does

Transforms audio with realistic piano hammer characteristics based on research from Penn State's acoustics department (Daniel A. Russell).  
Control two parameters:

- **Velocity (pp → ff)** — changes harmonic content and amplitude envelope
- **Hardness** — changes attack curve shape (soft spring vs hard spring model)

The processed audio can be auditioned and exported as WAV.

---

## Features

- Load WAV, MP3, FLAC, OGG
- Apply piano hammer envelope (power-law attack + exponential decay)
- Harmonic enhancement via soft saturation (`tanh`) for high velocities
- Real-time waveform display
- Frequency spectrum analyser (bass / mid / treble colour-coded)
- Note detection with cent deviation
- Export processed audio as WAV 16-bit

---

## Algorithm

```
1. Generate envelope:
   attack  = (t / Ta) ^ (1/C)   where C = 1.5 (soft) to 3.0 (hard)
   decay   = exp(-Rd × t)        where Rd = 2.0 (soft) to 5.0 (ff)

2. Apply envelope to samples

3. If velocity > 50%:
   enhanced = sample + (velocity - 0.5) × 0.4 × tanh(sample × 3.0)

4. Normalise
```

Reference: [Penn State Acoustics — Hammer Nonlinearity](https://www.acs.psu.edu/drussell/Piano/Dynamics.html)

---

## Dependencies

```bash
sudo apt-get install build-essential cmake \
    qtbase5-dev libsndfile1-dev portaudio19-dev libaubio-dev
```

---

## Build

```bash
chmod +x build.sh
./build.sh
./build/PianoHammer
```

---

## File structure

```
piano_morpher/
├── main.cpp
├── MainWindow.h / .cpp       GUI
├── AudioEngine.h / .cpp      piano hammer DSP + playback
├── WaveformWidget.h / .cpp   waveform display
├── SpectrumWidget.h / .cpp   spectrum analyser
├── CMakeLists.txt
└── build.sh
```

---

## License

MIT
