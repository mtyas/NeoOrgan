# NeoOrgan User Manual
*A Next-Generation Multi-Engine Organ & Additive Synthesizer*  
**by mtyas**

---

## 1. Introduction

**NeoOrgan** bridges the sonic heritage of classic electromechanical and acoustic organs with the expansive sound-design capabilities of modern additive synthesis and per-harmonic modulation.

Unlike sample libraries or simplified organ emulations, NeoOrgan features **five distinct, purpose-built sound engines**, a **dual-mode harmonic console** equipped with 16 drawbars and 16 dedicated LFOs, and a physical/circuit-modeled studio effects rack including an authentic dual-rotor Leslie speaker and 4-mode algorithmic reverb.

---

## 2. Interface Overview

![NeoOrgan Main GUI](screenshots/neoorgan_hammond_contour.png)

From top to bottom:

1. **Header**: Undo, Redo, A/B, the presets, the five organs and **MIDI Learn**. A dot in front of the preset's name means the sound has been changed since it was loaded.
2. **Three pages**: **Drawbars**, **Drawbar LFOs** and **Manuals & Cabinet**.
3. **The organ's own controls**: These change with the organ you choose.
4. **Effects and Master**: Rotary speaker, vibrato and amplifier, delay, reverb, swell and volume, with an output meter.
5. **Keyboard**: Shows and plays notes. With a split keyboard, the coloured edge shows which manual each key plays.

Drag the bottom-right corner to resize the window. Everything grows with it, and the size is saved in your project.

These work on every control:

- **Drag** to change it, or hold **Shift** for small steps. **Double-click** resets it.
- **Click the number** under a knob to type a value, with or without its unit. Note names such as `C3` work for the split points.
- **Right-click** to type a value, reset it, or connect a MIDI controller.
- **Rest the mouse** on it to read what it does.

Gold shows settings. Blue shows what moves by itself: the LFOs, and controls waiting for MIDI Learn. A faint control has no effect at the moment, for example the delay's knobs while its **Mix** is 0.

---

## 3. The 16 Harmonic Drawbars

NeoOrgan provides 16 harmonic intervals for each note:

| Number | Footage / Interval | Harmonic Multiplier | Classic Color Coding |
|:---:|:---:|:---:|:---:|
| 1 | **16'** (Sub-Octave) | 0.5× | Brown |
| 2 | **10 2/3'** (Sub-Fifth) | 0.75× | Brown |
| 3 | **5 1/3'** (Fifth) | 1.5× | Brown |
| 4 | **8'** (Fundamental) | 1.0× | White |
| 5 | **4'** (2nd Harmonic / 8ve) | 2.0× | White |
| 6 | **3 1/5'** (10th / Major 3rd) | 2.5× | Black |
| 7 | **2 2/3'** (3rd Harmonic / 12th) | 3.0× | Black |
| 8 | **2'** (4th Harmonic / 15th) | 4.0× | White |
| 9 | **1 3/5'** (17th / Tierce) | 5.0× | Black |
| 10 | **1 1/3'** (19th / Larigot) | 6.0× | Black |
| 11 | **1 1/7'** (21st / Septième) | 7.0× | Black |
| 12 | **1'** (8th Harmonic / 22nd) | 8.0× | White |
| 13 | **9th** Harmonic | 9.0× | Black |
| 14 | **10th** Harmonic | 10.0× | Black |
| 15 | **12th** Harmonic | 12.0× | Black |
| 16 | **16th** Harmonic | 16.0× | White |

### The Drawbars Page
- **Individual Drawbar Drag**: Click and drag vertically on any drawbar node (or anywhere within its column) to adjust its level between `0` (silent) and `8` (maximum amplitude).
- **Freehand Contour Drawing**: Click and drag horizontally across multiple drawbars to sculpt complex harmonic contours in a single gesture. A golden cubic Bezier curve smoothly interpolates between drawbar levels.
- **Type a level**: Click the number below a drawbar.
- **LFO depth**: Shift-drag, or drag the blue handle. The blue dot shows where the LFO has the drawbar now.
- **Double-click** resets a drawbar and its LFO depth. **Right-click** has more.
- **Harmonic Quick-Preset Buttons**:
  - `Sine (8')`: Isolates the fundamental 8' drawbar.
  - `Classic 888`: Traditional jazz organ foundation (`88 8000 000`).
  - `Full Plenum`: Full cathedral/rock registration with high brilliance.
  - `Odd / Hollow`: Emphasizes odd harmonics (clarinet/reed hollow tone).
  - `Bell Shimmer`: Upper partial peaks for crystalline chime and electric tones.
  - `Saw Slope`: 1/N harmonic amplitude decay replicating an analog sawtooth.
  - `Smooth`: Applies low-pass smoothing across the currently drawn curve.
  - `Random`: Generates musical randomized harmonic distributions.
  - `Clear All`: Resets all 16 drawbars to 0.

---

## 4. Drawbar LFOs

![NeoOrgan 16-LFO Matrix](screenshots/neoorgan_hammond_lfo.png)

The **Drawbar LFOs** page has an LFO for each of the 16 drawbars.

### Per-Harmonic Controls:
- **The picture**: Drag up or down for depth and sideways for speed. The dot shows where the LFO is now.
- **Waveform Selector**: Choose from `Sine`, `Triangle`, `Sawtooth`, `Square`, or `Random (Sample & Hold)`.
- **LFO Depth**: Sets the modulation depth applied to the drawbar level.
- **Tempo Sync Toggle (`SYNC`)**: Locks LFO rate to host DAW tempo subdivisions (1/1, 1/2, 1/4, 1/8, 1/16, etc.) or allows free-running Hertz rates (0.05 Hz to 20 Hz).
- **Rate Knob**: Sets modulation frequency or musical division.

### Modulation Physics & Zero-Clamping
NeoOrgan incorporates an intelligent zero-clamping bipolar modulation algorithm:
- When a drawbar level is at `0.0`, negative LFO swings remain cleanly clamped at `0.0`, preventing phantom loudness or phase distortion. Positive swings smoothly elevate the harmonic partial into audibility.
- When a drawbar is at maximum (`8.0`), positive LFO excursions are softly saturated, while negative excursions smoothly modulate downward.

### Global Helper Functions:
- **Phases: together / 90° / 360°**: Starts all LFOs together, each a quarter turn after the last, or spread evenly over one turn.
- **Sync all / Free all**: Ties all 16 LFOs to the DAW's tempo, or sets them free in Hz.
- **All sine / All random**: Gives every LFO that waveform.
- **Depths to 0**: Stops all LFOs.

---

## Manuals & Cabinet Page

The third button above the drawbars opens this page.

### Manuals

- **One Manual**: Every key plays the upper manual. This is how NeoOrgan has always worked.
- **Split Keyboard**: One keyboard plays all three. Keys below **Pedals To** play the pedals, keys below **Split At** play the lower manual, and the rest play the upper manual.
- **MIDI Channels**: A keyboard or pedalboard for each manual. Set **Lower Ch** and **Pedal Ch**; all other channels play the upper manual. Each manual has its own sustain pedal.
- **Lower Oct / Pedal Oct**: Moves a manual up or down by octaves, which helps when a short keyboard is split.

The lower manual has nine drawbars and the pedals have two. Each can be the same organ as the upper manual or a different one, with its own level. **Vibrato** sends them through the scanner together with the upper manual. Percussion and the LFO matrix belong to the upper manual.

### Rotary Cabinet

- **Mic Dist**: Close microphones (0.1 m) hear every turn of the horn. Distant ones (up to 3 m) hear less movement and more of the room.
- **Mic Angle**: How far apart the two microphones stand.
- **Horn/Drum**: Balance between the treble horn and the bass drum.
- **Horn Ramp / Drum Ramp**: How many seconds the rotors take to change speed. A real horn takes about a second and the heavy drum much longer, so the two drift apart and meet again. Slowing down takes a third longer than speeding up.
- **Speed**: Speed of both rotors.
- **Cabinet**: A loudspeaker between the preamp and the rotary speaker: a 1x12 combo, a 4x12 stack, a church PA or a pocket radio. Turn the rotary **Mix** down to hear it alone.

### Registrations

Twelve buttons hold the drawbars of all three manuals. Click one to use it. To change one, click **Store**, then the button. With **Keys** on, twelve keys starting at **First Key** pick registrations instead of playing, like the reversed keys of a console organ. Registrations are saved in your project.

### Hardware Drawbars

**Connect drawbars...** connects a drawbar controller, or any row of sliders:

- **Learn**: Choose a manual, then move each drawbar once, 16' first. The header of the panel shows which one is next.
- **B4 controller map**: Uses CC 12-20 for the upper manual, 21-29 for the lower manual, and 33 and 35 for the pedals.

If pulling a drawbar out makes NeoOrgan's drawbar go down, choose **Pulled out sends low values**.

### Tuning and MPE

- **Tune**, **Transpose** and **Wheel Bend**: Fine tuning in cents, transposing in semitones, and how far the pitch wheel bends.
- **Tuning**: Built-in scales, Scala files (.scl and .kbm) and MTS-ESP. The tuning is saved in your project.
- **MPE**: For MPE keyboards. Each key bends on its own (set **MPE Bend** to match your keyboard, usually 48 semitones), and pressing harder makes it up to twice as loud. While MPE is on, MIDI Channels mode plays the upper manual only.

Changing presets leaves your keyboard setup alone: the manual mode, splits, octaves, channels, registration keys and MPE.

---

## 5. Engine Reference

### 5.1 Hammond B3 Tonewheel Organ
Meticulous recreation of the vintage 1950s tonewheel architecture:
- **Key Click**: Recreates the electrical micro-arcing and contact bounce transients of the 9-busbar mechanical key switch. Includes authentic release click.
- **Leakage (Crosstalk)**: Introduces subtle inductive crosstalk and motor hum from adjacent tonewheels for vintage warmth.
- **Harmonic Percussion**:
  - **Harmonic**: Switches between `2nd (4')` and `3rd (2 2/3')` harmonic overtone.
  - **Decay**: `Fast` (~200ms) or `Slow` (~1000ms).
  - **Volume**: `Normal` (standard percussion level with slight drawbar attenuation) or `Soft`.

- **Age**: Weakens the wheels unevenly and adds leakage and a faint whirr, like a well-travelled organ.
- **Gear Tuning**: Uses the real gear ratios, which miss equal temperament by up to about a cent.

### 5.2 Vox Continental Combo Organ
The quintessential British transistor combo organ used by The Doors, The Beatles, and The Animals:
- **Flute / Reed**: Recreates the unique dual drawbar busbars. Blends between gentle sinusoidal filtering (*Flute*) and raw, raspy frequency-divided pulses (*Reed*).
- **Mixture IV**: Introduces a multi-rank chorus overtone cluster (2nd, 3rd, 4th, and 5th harmonics).
- **Vib Rate & Depth**: Transistorized vibrato oscillator circuit.
- **Bass Boost**: Engages low-frequency resonant shelving for solid, punchy bass lines.

### 5.3 Farfisa Compact Combo Organ
Classic Italian transistor combo organ famous for surf rock and 1970s punk:
- **Voice Rocker Tabs**: Directly engages vintage filter formant voicings: `Bass 16'`, `Strings 16'`, `Flute 8'`, `Oboe 8'`, `Trumpet 8'`, `Strings 8'`, and `Clarion 4'`.
- **Multi-Tone Booster**: Overdrives the harmonic divider filters with dedicated high-mid emphasis (`Boost Amt`).
- **Percussion Repeat**: Syncable repeating staccato percussion effect with selectable tempo divisions (`1/8`, `1/16`, `1/32`, etc.).

### 5.4 French Mechanical Barrel Organ (*Orgue de Barbarie*)
A tribute to traditional French street fairground and mechanical cylinder barrel organs:
- **Bellows Sag**: Simulates the pneumatic pressure drop of hand-pumped bellows under dense polyphony, causing characteristic pitch-droop and microtonal breathing.
- **Crank Speed**: Controls the rotational velocity of the mechanical cylinder and bellows pump, influencing tremulant pulsation and attack onset.
- **Wood Flue vs Brass Reed**: Blends between warm, mellow wooden bourdon pipes and buzzy brass reed ranks.
- **Tracker Knock**: Mechanical wooden clatter and pneumatic valve tap transients triggered on key strikes.
- **Tremulant**: Pneumatic air flutter valve producing classic waltz vibrato.

- **Type**: *Street Organ* has stopped wooden pipes and a hand crank. *Church Organ* has open metal pipes, steady wind and pipes on the left and right. *Harmonium* has two sets of free reeds that beat slowly, blown by foot bellows.
- **Paper Roll**: Loads a MIDI file and plays it like a punched roll. **Crank Speed** sets the tempo, and 1.8 plays it as written. While your DAW plays, the roll follows the song position instead. The file is saved in your project. Drum channels (10) are skipped.

### 5.5 Neo Spectral Additive Synthesizer
A futuristic, modern synthesizer engine built directly upon NeoOrgan's 16-partial additive core:
- **Morph**: Seamlessly warps the harmonic spectrum from warm pure fundamentals to metallic, inharmonic, or bell-like partial structures.
- **Spread**: Pans even and odd harmonics across the stereo field for wide, immersive textures.
- **Stretch**: Stretches the upper harmonics out of tune, for metal and glass.
- **Filter Section**: Resonant multi-mode ladder filter (`Low-Pass`, `Band-Pass`, `High-Pass`) with Cutoff and Resonance controls.
- **The filter's picture**: Drag the point sideways for Cutoff and up or down for Resonance. Blue shows how far the LFO and envelope move it.
- **Filter Envelope & LFO**: Dedicated modulation envelope and tempo-syncable LFO routed directly to filter cutoff.

---

## 6. Studio Effects Rack

### 6.1 Rotary Speaker (Leslie Simulation)
A comprehensive physical model of the classic dual-rotor speaker cabinet:
- **Physics Modeling**: Separate simulation of the high-frequency horn and low-frequency bass rotor drum, each with independent rotation speeds, inertia, and motor ramp times.
- **Doppler & Cabinet Reflection**: True acoustic Doppler pitch shifting, directional horn amplitude modulation, and internal cabinet enclosure filtering.
- **Speed Modes**: `Chorale` (Slow slow-motion swirl), `Tremolo` (Fast vibrato tremolo), and `Brake` (Motor stopped).
- **Interactive RPM Visualizer**: Click and drag directly on the animated rotating horn/drum graphic to dynamically speed up or slow down the rotors with your mouse!
- **Drive & Mix**: Integrated preamp tube drive and wet/dry blend.

### 6.2 Vibrato & Drive
- **Scanner Vibrato**: Models the 16-stage LC delay line and mechanical rotating scanner disc found in Hammond consoles. Select from `V-1`, `V-2`, `V-3` (pure vibrato) or `C-1`, `C-2`, `C-3` (vibrato mixed with dry signal for rich chorus).
- **Amplifier**: What the drive belongs to. **Organ Preamp** is the original. **Tweed Combo** is warm and sags when pushed, **Clean Combo** is scooped and glassy, **British Stack** is loud in the middle, and **Transistor Amp** stays clean until it suddenly doesn't. Add a loudspeaker with **Cabinet** on the Manuals & Cabinet page.
- **Tube Drive & Mix**: From subtle analog warmth to an aggressive overdriven growl. The amplifier is only heard as far as its **Mix** is turned up. **Tone** opens or closes its top end.

### 6.3 Stereo Delay
- **Modes**: `Digital Stereo`, `Ping-Pong`, and `Tape Echo`.
- **Controls**: `Time` (ms or synced beats), `Feedback` (repeats up to self-oscillation), `Tone` (high-frequency damping filter), and `Mix`.

### 6.4 Algorithmic Reverb
Four meticulously voiced algorithmic reverb programs:
1. **Cathedral Hall**: Majestic acoustic space with dense early reflections and long, lush tail.
2. **Spring Tank**: Dual-spring electromechanical reverb with authentic metallic twang, acoustic chirp, and physical spring dispersion.
   A second list picks the tank: **Studio** (the original), **Short** (two springs from a small combo), **Long** (three springs from a console, slow to answer and long to fade) or **Rattling** (cheap, wobbly and full of boing).
3. **Studio Plate**: Smooth, dense, bright plate reverberation ideal for leads and solos.
4. **Ambient Cloud**: Ethereal, shimmering reverb with integrated pitch-shifted delay loops and endless diffusion.
- **Controls**: `Decay` (reverberation time), `Damp` (high-frequency decay absorption), `Room` (room size and early reflection spacing), and `Mix`.

---

## 7. Master Section & Utilities

- **Swell**: Models the traditional organ swell expression pedal, non-linearly scaling volume and brightness.
- **Master Volume**: Overall output gain (-24 dB to +6 dB).
- **Velocity Sensitivity (`VELOCITY`)**: Allows keyboard velocity to dynamically modulate initial attack amplitude and filter brightness (can be set to `0` for authentic non-velocity-sensitive organ behavior).
- **Undo / Redo**: Instant multi-level undo/redo history tracking all drawbar, knob, and parameter modifications.
- **A B**: Keeps two versions of the sound to compare: click to switch, right-click to copy the one you hear to the other. B starts as a copy of A. MIDI assignments stay as they are, Undo starts afresh after a switch, and only the version you hear is saved with the project.
- **MIDI Learn**: Click `MIDI Learn` (it turns blue), move any UI control, and move a physical hardware slider, knob, or pedal on your MIDI controller to instantly map them.

---

## 8. Factory Presets

Click the preset name to open the list. Type to search in the names and models; click a star to mark a favourite, and **Favourites** to see only those. A click or the up and down keys load a preset while the list stays open, so you can try one after the other. Return, a double-click, Escape or a click outside close it.

NeoOrgan ships with 20 handcrafted factory presets:
1. **B3 Classic Gospel**: The definitive warm gospel organ (`88 8000 000`) with Leslie Chorale and gentle tube drive.
2. **Jimmy's Groove**: Gritty jazz organ registration with fast 3rd harmonic percussion and tube drive.
3. **Purple Rocker**: Hard rock organ with full plenum, saturated tube distortion, and screaming fast Leslie.
4. **Green Onions**: Tight, staccato R&B drawbar setting with snappy key click and scanner chorus `C-3`.
5. **Whiter Shade**: Melodic, soulful baroque-rock voicing with slow Leslie and spacious hall reverb.
6. **House of the Rising**: Chilly, hypnotic transistor combo organ with bright reed bite and spring reverb.
7. **Light My Fire**: Raw Vox Continental lead with Mixture IV and biting transistor vibrato.
8. **In-A-Gadda-Da-Vida**: Heavy psychedelic organ with fuzzy tube drive and dark spring twang.
9. **96 Tears Farfisa**: Punchy Farfisa Compact combo organ with repeating staccato percussion.
10. **French Montmartre**: Nostalgic French *Orgue de Barbarie* street organ with crank speed and pneumatic bellows breathing.
11. **Carnival Carousel**: Whimsical fairground carousel organ with wooden flue pipes and mechanical tracker knock.
12. **Cathedral Majesty**: Grand pipe-organ registration with full plenum and immense cathedral reverberation.
13. **Ethereal Shimmer**: Lush ambient pad using Ambient Cloud reverb and slow LFO drawbar modulation.
14. **Harmonic Waves**: Polyrhythmic 16-LFO matrix patch with evolving harmonic waveshapes.
15. **Cosmic Drone**: Deep sub-octave drone with sweeping resonant filter and ping-pong delay.
16. **Meditative Flutes**: Soft, serene church flutes with delicate spring tank ambience.
17. **Prog Rock Solo**: Screaming lead organ with 2nd harmonic percussion and overdriven rotary speaker.
18. **Ska Staccato**: Crisp, snappy British combo skank organ with sharp attack.
19. **Dream Sequence**: Ambient cloud soundscape with shifting additive partials.
20. **Neo Cyber Organ**: Futuristic additive organ with dynamic spectral morphing and tempo-synced filter modulation.

---

## 9. MIDI Implementation & Automation

All primary parameters can be automated via host DAW automation or mapped via MIDI Learn.

| Default CC | Parameter | Description |
|:---:|:---:|:---|
| **CC 1** | Modulation Wheel | Swell / Modulation depth |
| **CC 11** | Expression | Swell Pedal |
| **CC 64** | Sustain Pedal | Damper / Rotor Brake toggle |
| **CC 20** | Reverb Decay | Reverb time control |
| **CC 21** | Key Click | Hammond key click level |
| **CC 68** | Leslie Speed | Toggles between Chorale and Tremolo |

---

## 10. Technical Specifications

- **Plugin Formats**: CLAP (CLAP 1.2.7), VST3 (JUCE 7.0), Standalone Application.
- **Audio Architectures**: Stereo I/O, 44.1 kHz to 192 kHz sample rates supported.
- **Internal Precision**: 32-bit floating point DSP throughout, with 64-bit precision internal oscillators and oversampled saturation stages.
- **Zero Latency**: Pure algorithmic, instantaneous response suitable for live performance.

---
*NeoOrgan by mtyas — Released under GPLv3.*
