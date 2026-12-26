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

- **Age**: A well-travelled organ. The wheels are no longer equally loud and drift slowly, the motor hunts for its speed (by up to about 7 cents), worn teeth add a little octave and the top gets duller. It adds no noise of its own.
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
- **Bellows Sag**: How much wind the notes use up. Low pipes and full drawbars need the most. A big chord then sinks in pitch, gets softer and duller, and the bellows take a moment to fill again after it.
- **Crank Speed**: How fast the crank fills the bellows. Turn it slowly and the wind is weak and drops between the strokes; turn it fast and it is strong and steady. No two turns are quite the same. Its effect grows with **Bellows Sag**.
- **Wood Flue vs Brass Reed**: Blends between warm, mellow wooden bourdon pipes and buzzy brass reed ranks.
- **Tracker Knock**: Mechanical wooden clatter and pneumatic valve tap transients triggered on key strikes.
- **Tremulant**: A valve that shakes the wind. Its pace and depth wander, and each pipe answers with a delay of its own.

- **Type**: *Street Organ* has stopped wooden pipes and a hand crank. *Church Organ* has open metal pipes, steady wind and pipes on the left and right. *Harmonium* has two sets of free reeds that beat slowly, blown by foot bellows.
- **Paper Roll**: Loads a MIDI file and plays it like a punched roll. **Crank Speed** sets the tempo, and 1.8 plays it as written. While your DAW plays, the roll follows the song position instead. The file is saved in your project. Drum channels (10) are skipped.

### 5.5 Neo Spectral Additive Synthesizer
A futuristic, modern synthesizer engine built directly upon NeoOrgan's 16-partial additive core:
- **Morph**: The wave behind every drawbar, from 0 to 4: sine, pipe, saw, bell and vowel, with everything between.
- **Spread**: Pans even and odd harmonics across the stereo field for wide, immersive textures.
- **Stretch**: Stretches the upper harmonics out of tune, for metal and glass.
- **Filter Section**: Resonant multi-mode filter (`LP`, `BP`, `HP`, `Notch`) with Cutoff and Resonance controls.
- **The filter's picture**: Drag the point sideways for Cutoff and up or down for Resonance. Blue shows how far the LFO and envelope move it. When the LFO moves the morph, a strip above shows where the morph is.
- **Envelope**: Each note opens or closes the filter.
- **LFO**: Free or in time with your DAW. **LFO Moves** chooses what it moves: the **Cutoff**, the **Morph** or **Both**.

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
- **Modes**: `Digital Stereo`, `Tape Echo`, `Ping-Pong` and `Analog BBD`.
- **Controls**: `Time` (ms or synced beats), `Feedback` (repeats up to self-oscillation), `Tone` (high-frequency damping filter), and `Mix`.

### 6.4 Algorithmic Reverb
Four meticulously voiced algorithmic reverb programs:
1. **Cathedral Hall**: Majestic acoustic space with dense early reflections and long, lush tail.
2. **Spring Tank**: Dual-spring electromechanical reverb with authentic metallic twang, acoustic chirp, and physical spring dispersion.
   A second list picks the tank: **Studio** (the original), **Short** (two springs from a small combo), **Long** (three springs from a console, slow to answer and long to fade) or **Rattling** (cheap, wobbly and full of boing).
3. **Church Plate**: A large steel plate. It answers at once, is dense from the start and fades without an echo.
4. **Ambient Cloud**: Ethereal, shimmering reverb with integrated pitch-shifted delay loops and endless diffusion.
- **Controls**: `Decay` (reverberation time), `Damp` (high-frequency decay absorption), `Room` (room size and early reflection spacing), and `Mix`. All can be turned while you play.

---

## 7. Master Section & Utilities

- **Swell**: Models the traditional organ swell expression pedal, non-linearly scaling volume and brightness.
- **Master Volume**: Overall output gain (up to +12 dB).
- **Velocity Sensitivity (`VELOCITY`)**: Allows keyboard velocity to dynamically modulate initial attack amplitude and filter brightness (can be set to `0` for authentic non-velocity-sensitive organ behavior).
- **Undo / Redo**: Instant multi-level undo/redo history tracking all drawbar, knob, and parameter modifications.
- **A B**: Keeps two versions of the sound to compare: click to switch, right-click to copy the one you hear to the other. B starts as a copy of A. MIDI assignments stay as they are, Undo starts afresh after a switch, and only the version you hear is saved with the project.
- **MIDI Learn**: Click `MIDI Learn` (it turns blue), move any UI control, and move a physical hardware slider, knob, or pedal on your MIDI controller to instantly map them.

---

## 8. Presets

![The preset browser](screenshots/neoorgan_presets.png)

Click the preset's name to open the browser. On the left are **All presets**, your **Favourites**, the ones you used last, your own and the categories. Type to search, and click a star to mark a favourite. A click or the up and down keys load a preset while the list stays open, so you can try one after the other. A line below describes the one you hear. Return, a double-click, Escape or a click outside close it.

The arrows **<** and **>** and **Random** stay within what the browser shows, for example your favourites.

**Preset...** saves the sound under a name and category of your choice. Right-click one of your own presets in the browser to rename or remove it (it goes to the bin). They are files in the folder that **Preset...** opens.

NeoOrgan comes with 56 presets. The 37 of the first version are still there, under **Version 1**.

### Tonewheel

- **First Three Out**: The plain jazz registration with third harmonic percussion. Mod wheel for the fast rotors.
- **Smoky Ballroom**: Soft flutes and a deep chorus, far from the microphones. For slow ballads.
- **Forty Years On Tour**: A worn instrument: uneven wheels, a tired motor and a dull top.
- **Sunday Shout**: Everything out and the rotors at full speed.
- **Whistle and Hum**: The lowest and highest drawbars only, with a slow chorus.
- **Second Percussion Trio**: Short second harmonic percussion over hollow flutes.
- **Theatre Curtain**: A wide tremolo and warm middle drawbars, with a long tail.
- **Room Next Door**: The cabinet from three metres away, through the wall.

### Driven Tonewheel

- **Tweed on Ten**: A small valve combo pushed hard. Play fifths.
- **British Wall**: Straight into a stack, with the rotors standing still.
- **Highway Growl**: The rotary speaker's own amplifier at its limit, at full speed.
- **Transistor Riot**: Hard transistor clipping and a tape echo.
- **Broken Motor**: An old organ whose speed wanders, through a pushed combo.
- **Chapel on Fire**: Full drawbars through a church loudspeaker and a big plate.

### Combo Organ

- **Garage Reeds**: Bright reeds through a small amplifier with a rattling spring.
- **Paisley Flutes**: Soft flutes with a slow, deep vibrato.
- **Stab Machine**: Dry, short and shrill: for off-beat chords.
- **Liquid Light**: A thin reed organ in a cloud of repeats.
- **Seaside Pier**: All the tabs of the Italian organ, with a fast vibrato and a spring.
- **Space Tango**: Oboe and strings with the booster, bouncing from side to side.
- **Velvet Drone**: Two tabs, a long echo, and hours to go.
- **Pocket Transistor**: A combo organ out of a pocket radio.

### Fairground

- **Corner Barrel**: A small street organ turned by a tired arm. Big chords bend its pitch.
- **Merry-Go-Round**: Reeds and flutes at a good pace, shaken by the tremulant.
- **Steam Whistles**: Loud flutes only, with a wild tremulant.
- **Out of Breath**: The crank hardly turns: the wind drops between the strokes.
- **Clockwork Parade**: Valves and pallets louder than the pipes, with a short echo.

### Church & Chapel

- **Village Church**: Principals in a small stone church. The blower gives steady wind.
- **Full Organ Toccata**: Flutes, mixtures and reeds in a cathedral.
- **Vox Humana**: A quiet stop with a tremulant that never shakes twice in the same way.
- **Thirty-Two Foot**: Deep flutes for slow bass lines. The floor should move.
- **Kitchen Harmonium**: Two sets of reeds beating against each other, and feet on the bellows.
- **Lullaby Reeds**: The harmonium played softly, late at night.
- **Electric Chapel**: Tonewheels through the loudspeakers of a big plate-echoed church.

### Neo Keys

- **Glass Harmonium**: Rounded sines and a hint of bell. Clear and quiet.
- **Talking Drawbars**: The morph opens and closes the vowels by itself.
- **Bell Tower Keys**: Metallic bells with a filter that closes after the stroke.
- **Rubber Pluck**: A resonant filter with a quick envelope on every key.
- **Night Drive Lead**: A saw lead with a tape echo. One note at a time.
- **Hollow Notch**: Every partial a little out of tune, with a notch sweeping through.

### Neo Pads & Drones

- **Slow Vowels**: Both the morph and the filter breathe. Hold a chord for a long time.
- **Northern Lights**: Sixteen slow waves, one for each partial, in a big cloud.
- **Deep Station**: Low sines and a slow filter, for the floor of a track.
- **Frozen Plate**: Bells left to ring in steel for eight seconds.
- **Whale Song**: Partials that rise and fall at their own pace, far away.
- **Tape Choir**: Voices through a worn tape, a little out of tune.

### Rhythm & Motion

- **Partial Sequencer**: Each partial steps in a rhythm of its own, in time with the song.
- **Morph Gate**: The waveform swings on every beat.
- **Eighth Note Wah**: Tonewheel colours through a resonant filter that moves in eighths.
- **Falling Drawbars**: Tonewheels that sink away after each eighth, from the top down.
- **Random Lab**: Every partial jumps on its own dice, sixteen times a bar.
- **Repeat Offender**: The Italian organ's repeat percussion locked to sixteenths.

### Bass & Pedals

- **Left Foot**: Two drawbars and a long click: the bass pedals under your hands.
- **Tonewheel Fuzz Bass**: The same through a pushed British stack.
- **Rubber Sub**: A round synthetic bass whose filter snaps shut.
- **Formant Growl**: A vowel-like bass that talks in quarter notes.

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
