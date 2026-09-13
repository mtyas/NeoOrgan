# NeoOrgan

**A Next-Generation Multi-Engine Organ & Additive Synthesizer**  
*Created by [mtyas](https://github.com/mtyas)*

![NeoOrgan Hammond B3](docs/screenshots/neoorgan_hammond_contour.png)

NeoOrgan is an expressive, multi-paradigm virtual organ and additive synthesizer plugin. Built on modern C++20 and the JUCE / CLAP frameworks, NeoOrgan combines meticulous physical and circuit modeling of classic vintage organs with cutting-edge additive synthesis and deep harmonic modulation.

Whether you need the authentic grit and swirling Leslie rotor of a classic 1960s **Hammond B3**, the piercing transistor bite of a **Vox Continental**, the raw surf-rock punch of a **Farfisa Compact**, the mechanical nostalgia of a 19th-century French pneumatic **Barrel Organ**, or lush evolving soundscapes from the **Neo Spectral** additive engine, NeoOrgan delivers rich organic character and unprecedented sonic flexibility.

---

## Key Features

### 1. Five Distinct Sound Engines
- **Hammond B3 Tonewheel Organ**: Authentic 91-tonewheel generator modeling, adjustable contact key click (mechanical transient bounce), vintage tonewheel crosstalk/leakage, and classic touch-response harmonic percussion (2nd/3rd harmonics, normal/soft volume, fast/slow decay).
- **Vox Continental Combo Organ**: Transistor divider engine faithfully recreating the iconic British combo organ sound, featuring drawbar wave blending between mellow sinusoids (*Flute*) and bright filtered pulse waves (*Reed*), Mixture IV multi-rank slider, and classic transistor vibrato.
- **Farfisa Compact Combo Organ**: Italian transistor organ emulation with rocker voice tabs (`Bass 16'`, `Strings 16'`, `Flute 8'`, `Oboe 8'`, `Trumpet 8'`, `Strings 8'`, `Clarion 4'`), Multi-Tone Booster circuit, and syncable repeating percussion.
- **French Mechanical Barrel Organ (*Orgue de Barbarie*)**: Physical pneumatic simulation of fairground and street barrel organs. Features interactive hand-crank speed, pneumatic bellows pressure sag under heavy polyphonic chords, realistic wooden flue and brass reed pipe mixtures, mechanical tracker knock transients, and pneumatic tremulant.
- **Neo Spectral Additive Synthesizer**: Modern 16-harmonic additive engine with real-time harmonic spectral morphing, stereo harmonic spread, spectral tilt, resonant multi-mode ladder filter (LP, BP, HP), dedicated filter envelope, and tempo-syncable filter LFO.

![NeoOrgan 16-LFO Matrix](docs/screenshots/neoorgan_hammond_lfo.png)

### 2. Dual-Mode Harmonic Console
- **Interactive Harmonic Contour Canvas**: A 16-harmonic drawbar interface with a continuous Bezier curve overlay. Click and drag individual drawbars (0–8 scale) or effortlessly sketch complex harmonic curves directly across the canvas. Includes instant harmonic templates (*Sine 8'*, *Classic 888*, *Full Plenum*, *Odd/Hollow*, *Bell Shimmer*, *Saw Slope*, *Smooth*, *Random*, *Clear*).
- **16-Tonewheel LFO Modulation Matrix**: Every single harmonic drawbar possesses its own dedicated modulation LFO. Assign Sine, Triangle, Saw, Square, or Sample & Hold waveforms to individual harmonics. Supports tempo sync, polyrhythmic free rates, global phase offsets (90° quadrature, 360° circular spread), and authentic bipolar modulation with intelligent zero-clamping.

### 3. Studio-Grade FX Rack
- **Dual-Rotor Leslie Speaker**: Physics-based acoustic simulation of rotating high-frequency horn and low-frequency bass drum. Models mechanical motor acceleration/inertia, directional Doppler pitch shifting, amplitude modulation, and cabinet acoustic reflections. Features *Chorale (Slow)*, *Tremolo (Fast)*, and *Brake (Stop)* modes with an interactive visualizer: **click and drag the spinning rotor visualizer to dynamically manipulate motor speed on the fly!**
- **Vintage Vibrato / Chorus & Tube Drive**: Meticulous Hammond scanner vibrato delay line modeling (`V-1`, `V-2`, `V-3`, `C-1`, `C-2`, `C-3`) alongside warm, asymmetrical vacuum tube drive.
- **Stereo Delay**: Tempo-synchronized or free stereo cross/ping-pong delay with tone damping and feedback saturation.
- **4-Mode Algorithmic Reverb**:
  - **Cathedral Hall**: Grand sacred space with lush diffusion and cavernous decay.
  - **Spring Tank**: Vintage dual-spring electromechanical reverb tank with characteristic metallic chirp, dispersion, and boing.
  - **Studio Plate**: Dense, shimmering plate reverb inspired by vintage EMT units.
  - **Ambient Cloud**: Expansive ethereal reverberation with integrated shimmer pitch delay and boundless diffusion.

### 4. Workflow & Performance
- **20 Curated Factory Presets**: Covering gospel, jazz, rock, psychedelic, carnival, street fair, ambient, and modern synth patches.
- **User Preset Management**: Save, load, and manage custom user patches in clean JSON format.
- **Full MIDI Learn**: Assign hardware knobs, faders, and expression pedals to any parameter via one-click MIDI learn.
- **Comprehensive Undo / Redo**: 64-step history stack with full undo/redo support.
- **Cross-Platform & Format Support**: Native **CLAP**, **VST3**, and **Standalone** application for Windows, macOS, and Linux (plus **AU** on macOS).

---

## Gallery

| Hammond B3 (Harmonic Contour) | 16-Tonewheel LFO Matrix |
|:---:|:---:|
| ![Hammond Contour](docs/screenshots/neoorgan_hammond_contour.png) | ![LFO Matrix](docs/screenshots/neoorgan_hammond_lfo.png) |

| Vox Continental | Farfisa Compact |
|:---:|:---:|
| ![Vox Continental](docs/screenshots/neoorgan_vox.png) | ![Farfisa Compact](docs/screenshots/neoorgan_farfisa.png) |

| French Barrel Organ | Neo Spectral Synth |
|:---:|:---:|
| ![French Barrel Organ](docs/screenshots/neoorgan_barrel.png) | ![Neo Spectral](docs/screenshots/neoorgan_spectral.png) |

---

## Installation & Downloads

Pre-built binaries for Windows, macOS, and Linux are available on the [Releases](https://github.com/mtyas/NeoOrgan/releases) page.

### Plugin Paths:
- **Windows**:
  - CLAP: `C:\Program Files\Common Files\CLAP\NeoOrgan.clap`
  - VST3: `C:\Program Files\Common Files\VST3\NeoOrgan.vst3`
- **macOS**:
  - CLAP: `/Library/Audio/Plug-Ins/CLAP/NeoOrgan.clap`
  - VST3: `/Library/Audio/Plug-Ins/VST3/NeoOrgan.vst3`
  - AU: `/Library/Audio/Plug-Ins/Components/NeoOrgan.component`
- **Linux**:
  - CLAP: `~/.clap/NeoOrgan.clap`
  - VST3: `~/.vst3/NeoOrgan.vst3`

---

## Building from Source

### Prerequisites
- **CMake** 3.22 or higher
- Modern C++20 compiler:
  - **Windows**: Visual Studio 2022 (MSVC 19.30+)
  - **macOS**: Xcode 14+ / Apple Clang
  - **Linux**: GCC 11+ or Clang 13+ (and audio development libraries: `libasound2-dev libx11-dev libxinerama-dev libxext-dev libfreetype6-dev libgl1-mesa-dev`)

### Build Steps

```bash
git clone --recursive https://github.com/mtyas/NeoOrgan.git
cd NeoOrgan

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
```

The compiled binaries will be placed in `build/NeoOrgan_artefacts/Release/`.

---

## User Manual

For an in-depth guide to all features, engines, modulation matrices, drawbar registrations, and MIDI parameters, consult the [Comprehensive User Manual](docs/MANUAL.md).

---

## Support & Donations

To support my work and encourage me to do more, please consider leaving a tip at [https://ko-fi.com/mtyas](https://ko-fi.com/mtyas).

[![Support on Ko-fi](https://img.shields.io/badge/Ko--fi-Support%20My%20Work-ff5e5b?logo=ko-fi&logoColor=white)](https://ko-fi.com/mtyas)

---

## License

NeoOrgan is licensed under the **GPLv3 License**.

*Designed and developed by Matthew Tyas ([mtyas](https://github.com/mtyas)).*
