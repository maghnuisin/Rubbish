# PRD: Rubbish — Distortion / Saturation Effect (Version 3)

## Goal
A stereo distortion/saturation effect inspired by the warmth of tape and tube saturators and the screaming resonant filters of the MS-20. Its signature: distortion that responds to how the sound is played. A producer should be able to add anything from subtle warmth to aggressive crunch, keep the punch, and keep the low end clean.

Version 2 adds **Twist**: three EQ bells that move by themselves after the distortion, each driven by its own LFO, so a held note keeps twisting and evolving (inspired by Leon Switch, "Midrange Bass With Ableton Stock Plugins").

Version 3 moves the movement into its own **LFO section**: four LFOs, all visible at once, that can be dragged onto any knob in Rubbish (Serum-style, simplified), with a coloured ring on the knob to set how much it moves. LFOs 1–3 start on the three bells; LFO 4 is free for anything (e.g. Drive). Each LFO's shape is drawn on its own display, Serum-style: add and move points, bend each section inwards or outwards, snap to a grid, and set its Length up to 8 bars (e.g. a two-bar alternating pattern, or a simple shape repeating every 1/16). Plus Smooth, Jitter, Offset and Unipolar. Two more LFOs (5 and 6) are planned for a later version.

## Features

### Drive panel
| Parameter | Range | Default | Notes |
|---|---|---|---|
| Drive | 0–36 dB | 6 dB | Input gain into the distortion stage. Shown as 1–10 like an old analogue knob (1 = 0 dB, 10 = 36 dB, evenly spaced; default 2.5), with a volume-style wedge wrapped around the knob (thin at 1, widening steadily to 10). Typing a number sets the dial; typing "dB" after it sets decibels |
| Push | Off / On | Off | Makes the distortion hotter *and* harder (see Push behaviour below) |
| Character | Tape / Console / Tube / Sine Shaper / Diode / Rectifier | Tape | Dropdown menu. See Characters below |
| Clean Low | 20–500 Hz | 20 Hz (effectively off) | Everything below this frequency bypasses the distortion and is recombined cleanly |

### Characters
Rubbish's own designs (December 2026), replacing the Decapitator-modelled set. Tape, Console and Tube start from the original version 1 curves; Sine Shaper, Diode and Rectifier (added 2026-12-03, owner's pick of the "gnarly" options) were chosen by ear on the offline test bench. Each adds the "memory" that makes real analog gear react to how it's played (see `.claude/skills/distortion-dsp/` for the research behind each).

| Character | Sound | What makes it behave like the real thing |
|---|---|---|
| Tape | Warm, soft clipping (tanh); odd harmonics; levels off rather than getting endlessly dirtier | **Bloom:** loud sustained passages ease the drive back slightly (up to ~3 dB), so it squashes and breathes. **Self-erasure:** the top end softens as Drive rises (inaudible at Drive 0, about 9 kHz at full Drive) |
| Console | Stays clean, then bends over firmly; punchy and forward | **Transformer:** a saturating iron-core stage in front, so the low end (below ~150 Hz) saturates first, adding weight and a touch of even harmonics in the bass |
| Tube | Thick, buzzy (lopsided, even harmonics) | **Grid clamping:** loud peaks charge the coupling capacitor (about 10 ms in, 100 ms out), shifting the wave so sustained loud notes clip harder on one side than the first moment of a hit. Keeps its even-harmonic weight all the way up |
| Sine Shaper | Massive-style wavefolder: warm at Drive 0, a first fold by mid-Drive, two folds each side at full Drive; glassy and metallic | Left and right fold separately, which makes it wide (owner's choice) |
| Diode | Serum-style diode clipper: firm but smooth, gets thick and square rather than fizzy | Solved as the real circuit (resistor, capacitor, two silicon diodes), so it rounds its corners more the harder it's driven |
| Rectifier | Octave-up fuzz: part of the fuzz is flipped upwards, adding a ringing octave above the note that grows with Drive (faint at 1, almost as loud as the note at 10); buzzy and gnarly | Like a real octave-fuzz pedal (full-wave rectifier); its flipping makes DC that follows the playing level, removed inside the Character so it never thumps |

### Push behaviour
Push is not just extra gain:
- **Hotter:** adds +20 dB extra drive (Sine Shaper: 6 dB more folding, because its full 20 dB would fold too fast to keep free of aliasing; Rectifier: 10 dB more fuzz).
- **Harder:** Tape blends in a harder knee and darkens further; Console's knee comes in sooner and its transformer works harder; Tube starts more lopsided and clamps harder; Diode's capacitor rounds less, so its corners are sharper; Rectifier flips more of the sound, so the octave is louder.
- With Push on, Tape, Console and Diode reach their ceiling early, so Drive changes the sound less in the upper half; Tube keeps getting thicker.

### Filters panel
| Parameter | Range | Default | Notes |
|---|---|---|---|
| Low Cut | 20 Hz–2 kHz | 20 Hz | Resonant high-pass filter |
| Low Peak | 0–100% | 0% | Resonance of Low Cut; low values give a bass bump, high values howl |
| High Cut | 200 Hz–20 kHz | 20 kHz | Resonant low-pass filter |
| High Peak | 0–100% | 0% | Resonance of High Cut; can scream at high settings |
| Filter Order | Clean first / Scream | Clean first | Clean first = distortion → filters; Scream = filters → distortion |
| Filter Follow | −100% to +100% | 0% | Input loudness moves the High Cut: positive opens it on hits, negative closes it |

### Twist (new in version 2, simplified in version 3)
| Parameter | Range | Default | Notes |
|---|---|---|---|
| Twist | Off / On | Off | Off = the three bells are bypassed |

Per bell (3 bells, each with its own colour; defaults listed as Bell 1 / Bell 2 / Bell 3):
| Parameter | Range | Default | Notes |
|---|---|---|---|
| Freq | 20 Hz–20 kHz | 200 Hz / 700 Hz / 2 kHz | Bell's home position |
| Gain | −24 to +24 dB | 0 / 0 / 0 dB | Boost or cut |
| Q | 0–100% | 37.5% / 37.5% / 37.5% | Bell width, shown as a percentage: 0% = Q 0.20 (widest), 100% = Q 1.00 (narrowest) |

Each bell's Freq comes with its matching LFO already connected (LFO 1 → Bell 1 Freq, LFO 2 → Bell 2 Freq, LFO 3 → Bell 3 Freq) at 0%, so nothing moves until the ring is dragged. Version 2's per-bell Shape, Start and shared Sync are replaced by the LFO section.

Hybrid (owner, 2026-12-02): because LFOs 1–3 are part of the bells, each bell's row also has two shortcut knobs for its own LFO. They are not new settings; they are the same settings as elsewhere, so turning either copy moves the other:
| Shortcut | Is the same setting as | Notes |
|---|---|---|
| Move | The LFO n → Bell n Freq ring amount (−100% to +100%) | How far the bell sweeps. Same as dragging that ring |
| Rate | LFO n's Length (Sync on) or Speed (Sync off) | Shows whichever applies, labelled Length or Speed like the LFO panel |
LFOs 1–3 can still be dragged onto other knobs, and their rings can still be removed or bypassed.

### LFO section (new in version 3)
Four LFOs. LFOs 1–3 are coloured to match Bells 1, 2 and 3; LFO 4 is white and starts connected to nothing. Defaults listed as LFO 1 / LFO 2 / LFO 3 / LFO 4:
| Parameter | Range | Default | Notes |
|---|---|---|---|
| Mode | Draw / Random | Draw | Draw = plays the shape drawn on the display; Random = a smooth random wander (cannot be drawn) |
| Starting shape | Smooth / Triangle / Ramp up / Ramp down / Square | Smooth (all four) | Picking one loads it onto the display as editable points, replacing the current drawing (undoable). Not a DAW parameter |
| Grid | Off / 4 / 8 / 16 / 32 | Off | Divides the drawing's Length into equal steps that points snap to across time. Shift-drag ignores it |
| Sync | Off / On | On | Each LFO has its own Sync. On = Length locks to the DAW tempo and song position |
| Length (Sync on) | 1/16T, 1/16, 1/16D, 1/8T, 1/8, 1/8D, 1/4T, 1/4, 1/4D, 1/2T, 1/2, 1/2D, 1, 2, 4, 8 bars | 1 bar / 2 bars / 1/2 / 1/4 | How long one pass through the drawing lasts, shortest to longest. T = triplet (⅔ length), D = dotted (1½ × length) |
| Speed (Sync off) | 0.01–10 Hz | 0.5 / 0.3 / 0.8 / 1 Hz | One knob shows whichever applies (labelled Length or Speed) |
| Start | 0–360° | 0° / 120° / 240° / 0° | LFO start phase |
| Smooth | 0–100% | 0% | Rounds off sharp corners and jumps so they glide |
| Jitter | 0–100% | 0% | Adds randomness so the movement never repeats exactly |
| Offset | −100% to +100% | 0% | Shifts the middle of the wobble up or down |
| Unipolar | Off / On | Off | On = sweeps only one way from the knob's position |

Version 3's Shape dropdown and Curve knob are replaced: Smooth/Triangle/Ramp become starting shapes, Random wander becomes Random mode, and Curve's job is done by bending sections on the display.

LFO display (one per LFO, all four visible at once; works like the Twist display):
- Shows the drawn shape in the LFO's colour, with a moving dot at the current position.
- Faint lines mark beats and bars when Sync is on (e.g. at 2 bars, a line at the bar change); Grid lines show when Grid is on.
- Click an empty spot to add a point (up to 32 points per LFO).
- Drag a point to move it.
- Double-click a point to delete it.
- Each section between two points has a handle at its middle: drag it up to bow the section outwards (convex), down to bow it inwards (concave).
- Double-click a handle to straighten its section.
- The first and last points always sit at the same height, so the loop joins up without a jump.
- Undo button on each display: steps back through that LFO's last 20 drawing changes (points, bends, loading a starting shape). Knob moves are not undone.
- In Random mode the display shows the wander and can't be drawn on.

Connections (the coloured rings):
| Parameter | Range | Default | Notes |
|---|---|---|---|
| Amount (one per LFO per knob) | −100% to +100% | 0% | How far that LFO moves that knob; negative sweeps the opposite way. On a bell's Freq, 100% = ±3 octaves (same as version 2's Move) |

- Knobs that can take an LFO (20): each bell's Freq, Gain and Q; Drive; Clean Low; Low Cut; Low Peak; High Cut; High Peak; Filter Follow; Dynamics Restore; Spread; Mix; Output.
- No connection limit: every LFO can connect to all 20 knobs at once, and one knob can have rings from all four LFOs.
- Switches and dropdowns (Push, Character, Twist, Mode, Starting shape, Grid, Sync, Unipolar, Auto Gain, Delta, Filter Order) and the LFOs' own controls cannot take an LFO.

### Output panel
| Parameter | Range | Default | Notes |
|---|---|---|---|
| Dynamics Restore | 0–100% | 0% | Reapplies the clean input's moment-to-moment volume shape to the distorted signal |
| Spread | 0–100% | 0% | Distorts the stereo sides differently from the centre to add width |
| Auto Gain | Off / On | On | Keeps average output loudness close to the input's as Drive changes |
| Mix | 0–100% | 100% | Dry/wet blend |
| Output | −24 to +12 dB | 0 dB | Final level |
| Delta | Off / On | Off | Outputs only what the plugin adds (processed minus dry) |

## Behaviour
- Signal flow: Clean Low split → distortion and filters (in the chosen Filter Order) → Twist → recombine low band → Dynamics Restore → Auto Gain → Mix → Output → safety limiter. The LFOs move knobs anywhere in this chain; the safety limiter stays last.
- Supports mono and stereo tracks; no other channel layouts.
- All parameters are smoothed so moving them never clicks or zips.
- All parameters are automatable by the DAW, and the full state is saved and restored with the DAW project.
- Distortion stage is oversampled 8x internally, plus antiderivative antialiasing on each curve, to prevent aliasing (digital fizz). No user control. Latency is reported to the host.
- Safety limiter on the output: output can never exceed 0 dBFS, however high Drive, Push and Peak are set.
- Filter resonance must never become unstable or blow up at any setting, including 100% Peak with Push on.
- Dynamics Restore and Filter Follow share one input-loudness tracker with a fixed, tuned reaction speed (no user control).
- Spread must stay mono-compatible: summing to mono must not cause noticeable cancellation or level loss.
- Clean Low uses a low-latency crossover; at 20 Hz the plugin behaves as if no split exists.
- Delta ignores Mix and Auto Gain, and plays at a level where the added content is clearly audible.
- Twist only processes the band above the Clean Low split, so Clean Low keeps protecting the low end.
- An LFO can never push a knob past that knob's own range.
- With all ring amounts at 0%, Rubbish sounds exactly like version 2 with Move at 0%.
- With Twist off, LFOs connected to other knobs (e.g. Drive) keep moving them; only the bells are bypassed.
- Drawn shapes (points and bends) are saved and restored with the DAW project. They are not DAW-automatable; Length/Speed, Start, Smooth, Jitter, Offset, Unipolar, Mode, Grid and Sync are.
- Changing the drawing while it plays never clicks: the LFO glides to the new shape.
- Projects saved before drawn shapes open sounding the same: Smooth/Triangle/Ramp load as that starting shape with the old Curve turned into matching bends; Random wander opens in Random mode.
- Unipolar with a positive amount sweeps up from the knob's position; with a negative amount, down.
- Every ring amount is a DAW parameter: automatable, and saved and restored with the DAW project.
- Moving LFOs never click or zip on any knob, including Output, Mix, Clean Low and the filter cutoffs.
- Filters and bells stay stable when moved by LFOs at full speed and full amount.
- Projects saved with version 2 open sounding the same: each bell's Move becomes the ring amount on its Freq, and its Shape, Speed and Start move into the matching LFO (shared Sync copied to all three; LFO 4 starts at its defaults).
- With Sync on, LFO positions follow the DAW song position, so the same bar sounds the same on every playback and bounce (Random mode and Jitter included).
- With Sync off, LFOs run freely from when playback starts.
- LFO shapes are click-free: the Ramp's snap back, a Square's edges and any drawn jumps are smoothed.
- Switching Twist on or off never clicks.
- Twist volume jumps are handled by the existing Auto Gain and safety limiter (no extra Twist level control).
- Bells stay stable at every setting, including all three at +24 dB with Push on.
- Switching Character or Push crossfades so it never clicks.
- No Character ever collapses to silence: a quiet signal at full Drive and Push stays clearly audible.
- Projects saved with an older Character list open on the nearest current Character. From versions 1–2 (Tape / Console / Tube / Synth): Synth → Diode, the rest unchanged. From the Decapitator-study list (Tape / Tube / Heavy / Edge / Grit): Heavy → Tube, Edge → Console, Grit → Tube.
- Character checks (`tools/character-check`): every Character stays finite with extreme input, gives silence for silence, keeps a −40 dBFS note clearly audible at full Drive and Push, and keeps aliasing on a ~5 kHz note at full Drive (Push off and on) below −90 dB relative to the note.
- The analog-memory effects (Tape bloom, Tube clamping) are fixed parts of each Character's sound, not a level control: "Touch" (louder input = more distortion as a feature) stays out of scope.
- Sound-quality acceptance: in blind, volume-matched listening tests on drums, bass, vocals and synth, each Character is judged musically usable, with no audible aliasing at any Drive setting.

## Interface Layout
- **Compact layout (owner, 2026-12-03):** default window about 924 × 610 (30% smaller than before), with bigger knobs. Three rows:
- **Top row:**
  - Left: Twist display, with the Twist toggle at the top.
  - Display shows the three notches moving live in their colours, the combined EQ curve, and a faint bar under each notch showing how far it can roam.
  - Each notch has a coloured dot: drag left/right = Freq, drag up/down = Gain, scroll wheel = Q. Dots and knobs always stay in sync.
  - Right: one LFO panel with four coloured tabs (LFO 1–4). Click a tab to show that LFO in the panel; drag a tab onto a knob to connect that LFO. More tabs (LFOs 5 and 6) can be added later without a redesign.
  - The LFO panel shows the chosen LFO's drawable display with an Undo button, one row of switches (Mode, Starting shape, Grid, Sync, Unipolar), its Length/Speed, Start, Smooth, Jitter and Offset knobs, and a label listing what it is connected to.
- **Middle row:** the three notches side by side across the full width. Each notch has its coloured name and its own Freq, Gain, Q, Move and Rate knobs, each with its name.
- **Assigning LFOs (simplified Serum):**
  - Drag an LFO's handle onto a knob to connect it; a ring in that LFO's colour appears around the knob.
  - Setting the amount: drag up for positive, down for negative, in one continuous motion (the ring shrinks to nothing at 0% and then grows around the knob the opposite way). With one LFO on a knob, the handle is the knob's own position dot (it gets a ring in the LFO's colour on hover) and the rest of the knob, rings included, turns the knob as normal. With two or more LFOs on a knob, each ring is grabbed directly. Hovering or dragging shows the amount.
  - A knob with several LFOs shows one ring per LFO.
  - A knob only makes room for the rings it has: it gets slightly smaller when rings are added, so knobs without LFOs stay big.
  - Right-click anywhere on a knob (the knob, its name, its value or its rings) to get a menu with, for each LFO on that knob, **Bypass** and **Remove**.
  - Bypass switches one ring off without losing its amount: the ring turns grey and the knob stops moving; un-bypassing brings it back exactly as it was. Bypass is saved with the project but is not a DAW parameter. Switching it on or off never clicks.
  - Remove disconnects the LFO from that knob (its amount goes to 0%).
- **Bottom row**, three compact panels, left to right, following signal flow: **Drive | Filters | Output**, each with its knobs in a single row where possible.
- Drive panel: Drive knob (biggest knob in the lower panels), with the Character dropdown, Push toggle and Clean Low small knob in a column beside it.
- Filters panel: Low Cut knob with its Peak knob beside it; High Cut knob with its Peak knob beside it; Filter Follow knob.
- Output panel (far right): Dynamics Restore, Spread, Mix and Output knobs, Auto Gain and Delta toggles, vertical output level meter.
- Vertical input level meter on the far left, mirroring the output meter on the right.
- Both meters show the current peak level as a number in dB at the top of the meter.
- Filter Order is a swap button (↔ icon) placed between the Drive and Filters panels. Clicking it toggles Clean first / Scream, and the two panels swap places so the one on the left is processed first (Scream shows Filters before Drive). Hovering the button shows the current order.
- Knobs: vertical drag; Shift/Cmd/Ctrl-drag for fine adjustment; double-click resets to default; scroll wheel nudges; exact value with unit shown on hover/drag; click the value to type one.
- No bypass button (the DAW provides it).
- Resizable window; all text readable on a laptop screen.
- Plugin name everywhere (DAW plugin list, window title, code, files and bundle IDs): `Rubbish`.
- **Look (owner, 2026-12-02): custom "grimy / trashy" Idiot Audio look**, as agreed in the mock-up (https://claude.ai/artifact/H1kfAsKsshyCEX1AaeBoCV):
  - Dirty charcoal background; panels like worn metal with a screw in each top corner; each panel's name on a strip of masking tape (marker-pen writing).
  - Header across the top: "RUBBISH" logo (dirty stencil font), a "by Idiot Audio" tape sticker, and a hazard-yellow warning stripe under it.
  - Knobs: black rubber with a dotted scale, a faint groove and a pointer line ending in a dot. No coloured value arc. The pointer and dot are chalk white, or the LFO's colour when one LFO is on the knob (grey when bypassed). Move knobs show their sweep in the notch's colour.
  - Drive knob is the biggest, shown 1–10, with a volume-style wedge wrapped around it (thin at 1, widening to 10).
  - Switches are small stomp buttons with a yellow LED; menus look like the same buttons with ▾.
  - Displays (Twist and LFOs) look like old dark screens with faint scan lines; notches and LFOs keep their colours.
  - Fonts, bundled in the plugin: Rubik Dirt (logo), Permanent Marker (tape labels, notch and LFO names), Space Mono (values and small labels). Rubik Dirt and Space Mono: SIL Open Font License; Permanent Marker: Apache 2.0. Licence files in Resources/fonts.
- The bells are called **notches** everywhere on screen and in the DAW (Notch 1–3, NOTCHES panel); hidden parameter IDs don't change.

## Out of Scope (for now)
- 3-band Low/Mid/High split with per-band amounts and linear-phase option *(shelved for a later version)*
- Touch (louder input = more distortion) *(shelved for a later version)*
- A 4th Twist bell *(shelved for a later version)*
- A Twist "Tame" compressor knob *(shelved; revisit if loud sweeps sound squashed)*
- Unison (Voices, Detune, Width) for a Reese from a single sine or square *(shelved for a later version)*
- LFOs 5 and 6 *(planned for a later version; room is reserved in the layout)*
- A shape library (saving drawn shapes to reuse in other projects)
- Copying a shape from one LFO to another
- Freehand "pencil" drawing (painting many points at once)
- Redo in the LFO displays (Undo only)
- Burst effects *(next version)*: "it can apply drastic and cool effects for short intervals (for example 1/8 note to 1/1 note)… Tape stops and slow downs and bit crush+gate fx. We can use an lfo to control the interval it turns on and off - like a one shot lfo." Effects: Tape stop, Slow down, Bitcrush + Gate, Stutter/Repeat, Reverse, Tape start. Started by both a repeating pattern and a one-shot button.
- LFO extras: Steps, Hold, Retrigger, Rate multiplier, speeds above 10 Hz *(shelved for a later version)*
- An LFO moving another LFO's settings
- A switch to put Twist before or after Drive
- An extra drive-and-squash stage after Twist *(owner chose more LFO options instead)*
- Surprise me / randomise
- Filter-curve or other visual displays, except the Twist display and the LFO displays
- Preset browser or built-in preset library
- Step sequencers or any automatic modulation besides Filter Follow and the four LFOs
- Sidechain input
- A/B comparison and in-plugin undo/redo (except Undo in the LFO displays)
- MIDI learn
- Surround or multichannel layouts
- User-adjustable oversampling or reaction speeds
