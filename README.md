# NeoOrgan

**A Next-Generation Multi-Engine Organ & Additive Synthesizer**  
*Created by [mtyas](https://github.com/mtyas)*

[![Presets](https://img.shields.io/badge/Presets-20%20Curated%20Factory-purple.svg?style=for-the-badge)](docs/MANUAL.md#factory-presets)
[![Latest Release](https://img.shields.io/github/v/release/mtyas/NeoOrgan?color=brightgreen&label=Download%20Release&style=for-the-badge)](https://github.com/mtyas/NeoOrgan/releases/latest)
[![Formats](https://img.shields.io/badge/Formats-VST3_%7C_CLAP_%7C_AU_%7C_LV2_%7C_Standalone-green.svg?style=for-the-badge)](https://github.com/free-audio/clap)
[![License](https://img.shields.io/badge/License-GPL_3.0-lightgrey.svg?style=for-the-badge)](LICENSE)
[![Support on Ko-fi](https://img.shields.io/badge/Ko--fi-Support%20My%20Work-ff5e5b?logo=ko-fi&logoColor=white&style=for-the-badge)](https://ko-fi.com/mtyas)

---

> ### ⚡ Quick Action & Links
> - [📥 **Download Pre-Built Binaries (Windows / macOS / Linux)**](https://github.com/mtyas/NeoOrgan/releases/latest)
> - [📖 **Read Complete User Manual (`docs/MANUAL.md`)**](docs/MANUAL.md)
> - [🎛️ **Studio Ecosystem Routing (Pairs Well With)**](#-pairs-well-with-studio-ecosystem-synergy)

---

## 🎶 Sonic Character & Overview

From the grit and swirling Doppler rotation of a classic 1960s **Hammond B3**, the piercing psychedelic transistor bite of a **Vox Continental**, and the raw surf-rock punch of an Italian **Farfisa Compact**, to the nostalgic mechanical clatter of a 19th-century French pneumatic **Barrel Organ** and the modern crystalline soundscapes of the **Neo Spectral** additive engine, **NeoOrgan** brings five centuries of organ history and futuristic synthesis into a unified virtual instrument.

Built with modern C++20 and JUCE 8, NeoOrgan goes far beyond static sample playback. Every engine models the physical, electrical, and pneumatic reality of its source: mechanical key click bounces, scanner vibrato delay networks, vacuum tube saturation, and realistic air pressure physics.

---

## 🌟 Innovation Spotlight: Standout Breakthroughs

> [!IMPORTANT]
> ### 🎪 French Mechanical Barrel Organ (*Orgue de Barbarie*)
> Most virtual organ plugins restrict themselves to standard electrical tonewheels and transistor combos. NeoOrgan models a rare, deeply characterful **physical air instrument**:
> - **Pneumatic Bellows Pressure Sag**: Unlike electric tonewheels which produce infinite stable power, a mechanical barrel organ relies on a hand-cranked pneumatic bellows. When you strike dense 10-note chords, air rushes through dozens of pipes simultaneously, abruptly dropping the internal bellows pressure. This causes the pitch across all notes to sag naturally and the timbre to dynamically choke—recreating the fragile acoustic charm of vintage Parisian street organs and fairground carousels.
> - **Mechanical Tracker Knock Transients**: Models the acoustic percussive impact of physical wooden levers and trackers knocking together as valves open and close.
> - **Continuous Hand-Crank Momentum**: Manipulate virtual cranking speed in real time to introduce expressive mechanical wow, flutter, and pitch variation.

> [!TIP]
> ### 🎛️ Dual-Mode Harmonic Console & 16-Tonewheel LFO Matrix
> Drawbars aren't just static sliders. NeoOrgan provides an **Interactive Harmonic Contour Canvas** where you can sketch continuous Bezier curves across all 16 harmonic partials. Furthermore, the **16-Tonewheel LFO Matrix** assigns an independent modulation oscillator to *every single drawbar*, enabling polyrhythmic harmonic movement, quadrature phase sweeps, and living timbral animation.

---

<p align="center">
  <img src="docs/screenshots/neoorgan_hammond_contour.png" alt="NeoOrgan Hammond B3 Harmonic Canvas" width="100%">
</p>

---

## 🎛️ Pairs Well With: Studio Ecosystem Synergy

NeoOrgan is an integral member of the **MTYAS Audio Suite**, pairing seamlessly with modular MIDI sequencers and spectral multi-band splitters:

```
               +--------------------------------------+
               |          MidiFlux (Sequencer)        |
               | - Diatonic chord voicings & strum    |
               | - Scale-locked harmonic progressions |
               +-------------------+------------------+
                                   | MIDI Note Stream
                                   v
               +--------------------------------------+
               |          NeoOrgan (Multi-Engine)     |
               | - B3 / Vox / Farfisa / Barrel / Neo  |
               | - Dual-rotor Leslie Doppler speaker  |
               +-------------------+------------------+
                                   | Stereo Swirling Audio
                                   v
               +--------------------------------------+
               |          OmniSplit (Audio FX)        |
               | - Isolate Mid/Side stereo horn bloom |
               | - Surgical mono bass rotor control   |
               +--------------------------------------+
```

### 1. ✂️ NeoOrgan $\to$ OmniSplit (Rotary Speaker Mid/Side & Spatial Deconstruction)
- **Why It Pairs**: The Leslie rotary speaker simulation produces a wide, swirling stereo Doppler field that is phase-modulated across the stereo spectrum. However, heavy stereo modulation on the low-frequency rotor can introduce phase cancellations and low-end mud in a dense club or studio mix.
- **Workflow**: Route NeoOrgan's stereo output into **OmniSplit**. Activate OmniSplit's **Mid/Side Splitter** or **Phase / Spatial Splitter**:
  - Keep the **Mid (In-Phase Mono)** channel clean and punchy, locking the organ's fundamental 16' and 8' tonewheel frequencies firmly in the center.
  - Apply an independent tape saturator, stereo delay, or dimensional chorus exclusively to the **Side (Spatial Out-of-Phase)** rotary horn reflections. The result is a colossal stereo swirling bloom with zero low-end phase compromise.

### 2. 🎹 MidiFlux $\to$ NeoOrgan (Organ Strumming & Generative Comping)
- **Why It Pairs**: Organists rarely strike all notes of a chord simultaneously; they roll and strum notes to accentuate mechanical key click transients and drawbar harmonics.
- **Workflow**: Place **MidiFlux** before NeoOrgan. Use MidiFlux's **Chord Generator** block with alternating **Strum Delay (15–35 ms)** and the **Scale Progression Sequencer** to feed natural gospel and jazz comping into NeoOrgan's Hammond B3 or Farfisa engine.

---

## 📸 Engine Tour & Visual Gallery

| Hammond B3 (Harmonic Contour) | 16-Tonewheel LFO Modulation Matrix |
|:---:|:---:|
| ![Hammond Contour](docs/screenshots/neoorgan_hammond_contour.png) | ![LFO Matrix](docs/screenshots/neoorgan_hammond_lfo.png) |
| *Iconic 91-tonewheel generator modeling, adjustable key-click bounce, and continuous Bezier harmonic drawbar canvas.* | *Dedicated tempo-syncable LFO per harmonic drawbar for evolving spectral animation and rhythmic phase sweeps.* |

| French Mechanical Barrel Organ | Neo Spectral Additive Synthesizer |
|:---:|:---:|
| ![French Barrel Organ](docs/screenshots/neoorgan_barrel.png) | ![Neo Spectral](docs/screenshots/neoorgan_spectral.png) |
| *Physical pneumatic bellows simulation with heavy-chord pressure sag, wooden tracker knock, and crank momentum.* | *16-harmonic modern additive synthesis engine with resonant ladder filter, envelope tracking, and stereo spread.* |

| Vox Continental Combo | Farfisa Compact Combo |
|:---:|:---:|
| ![Vox Continental](docs/screenshots/neoorgan_vox.png) | ![Farfisa Compact](docs/screenshots/neoorgan_farfisa.png) |
| *Classic British transistor divider organ with wave blending between Sine Flute and bright Reed pulses.* | *Italian vintage combo organ with Multi-Tone Booster circuit and syncable repeating percussion tabs.* |

---

## 📦 Downloads & Installation

Pre-built binary packages for **Windows**, **macOS** (Universal), and **Linux** are available on the [**Releases Page**](https://github.com/mtyas/NeoOrgan/releases):

| Format | Windows Destination | macOS Destination | Linux Destination |
| :--- | :--- | :--- | :--- |
| **VST3** | `C:\Program Files\Common Files\VST3\NeoOrgan.vst3` | `/Library/Audio/Plug-Ins/VST3/NeoOrgan.vst3` | `~/.vst3/NeoOrgan.vst3` |
| **CLAP** | `C:\Program Files\Common Files\CLAP\NeoOrgan.clap` | `/Library/Audio/Plug-Ins/CLAP/NeoOrgan.clap` | `~/.clap/NeoOrgan.clap` |
| **AU** | — | `/Library/Audio/Plug-Ins/Components/NeoOrgan.component` | — |
| **LV2** | `C:\Program Files\Common Files\LV2\NeoOrgan.lv2` | `/Library/Audio/Plug-Ins/LV2/NeoOrgan.lv2` | `~/.lv2/NeoOrgan.lv2` |
| **Standalone** | Any directory (`NeoOrgan.exe`) | `/Applications/NeoOrgan.app` | `/usr/local/bin/NeoOrgan` |

---

## ⚙️ Architecture & Engineering Specifications

- **C++20 & JUCE 8 Framework**: Fully vector-optimized DSP pipeline.
- **Zero-Allocation Audio Thread**: Real-time memory safety ensures zero audio dropouts or buffer underruns at 32-sample buffer sizes.
- **Full MIDI Learn & 64-Step History**: Right-click any parameter to bind to hardware MIDI faders; seamless undo/redo support.

### Building from Source

```bash
git clone --recursive https://github.com/mtyas/NeoOrgan.git
cd NeoOrgan
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
```

The LV2 bundle is built alongside the other formats by default. To build just
the LV2 target, or to disable it, use:

```bash
cmake --build build --target NeoOrgan_LV2 -j
cmake -B build -DCMAKE_BUILD_TYPE=Release -DNEOORGAN_BUILD_LV2=OFF
```

#### Cross-compiling LV2 for Linux arm64

On a Debian/Ubuntu host, install an arm64 cross toolchain and the arm64
development packages, then use the provided toolchain file:

```bash
sudo dpkg --add-architecture arm64
sudo apt-get install --no-install-recommends \
  cmake ninja-build pkg-config crossbuild-essential-arm64 qemu-user-static \
  libasound2-dev:arm64 libfreetype6-dev:arm64 libfontconfig1-dev:arm64 \
  libx11-dev:arm64 libxext-dev:arm64 libxinerama-dev:arm64 \
  libxcursor-dev:arm64 libxrandr-dev:arm64

./scripts/build-arm64.sh
```

The script builds only `NeoOrgan_LV2` into `build-arm64/NeoOrgan_artefacts`.
`qemu-user-static` is required because JUCE runs an LV2 manifest helper as part
of the build. If you use a relocatable sysroot instead of the distro cross
packages, set `NEOORGAN_ARM64_SYSROOT` to the sysroot root directory.

---

## ☕ Support & Community

If NeoOrgan inspires your music, please consider supporting ongoing development:

[![Support on Ko-fi](https://img.shields.io/badge/Ko--fi-Support%20My%20Work-ff5e5b?logo=ko-fi&logoColor=white)](https://ko-fi.com/mtyas)

---

## 📄 License

NeoOrgan is licensed under the **GPLv3 License**.  
Crafted by **Matthew Tyas** ([mtyas](https://github.com/mtyas)).
