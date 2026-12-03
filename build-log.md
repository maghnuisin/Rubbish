# Rubbish — Build Log

One entry per session, newest at the top. Each entry: what changed, what was decided, what's open, what's next.
Read this at the start of every session. Add an entry at the end of every session.
(A copy is also kept in the claude.ai "Rubbish" project as docs/build-log.md; this file in the repo is the main one.)

---

## 2026-12-03 — Compact window: one tabbed LFO panel, bigger knobs

- **Owner asked:** one LFO display with tabs to flick between LFOs, bigger knobs, window 30% smaller. Mock-up approved ("Yes, build it").
- **Built:** window now 924×610 (scales 90–240%). Top row: Twist | one LFO panel with four coloured tabs (click = show, drag onto a knob = connect). Middle: the three notches side by side, each knob named. Bottom: In meter | Drive (Character, Push, Clean Low beside it) | swap | Filters | Output (with meter). Smaller panel titles, header, meters.
- **Knobs bigger:** knobs no longer keep empty space for four LFO rings; a knob shrinks a little only when rings are actually on it. Name, knob and value are kept together.
- **Differences from the mock-up:** meters stay in the bottom row (the mock had them full height) so knobs get the width. Filters knobs are smaller than in the old big window; everything else is the same size or bigger.
- **Checks:** lfo-check all passed, mod-check unchanged, auval passes, pluginval strictness 10 (VST3 and AU, window tests) passes. DSP check: no audio code changed. prd.md layout updated; README screenshot updated.
- **Rectifier (octave-up fuzz) tried offline** (owner picked it from four gnarly options: Rectifier, Starved Fuzz, Hard Fold, Bitcrusher; testing note 13). Added to `tools/distortion-bench` only, not the plugin, and prd.md unchanged until the owner likes it. A tanh fuzz, partly flipped up (full-wave rectified) so it adds an octave above the note, with first-order antialiasing and a 30 Hz DC filter. The octave grows with Drive: about 19 dB under the note at Drive 1, 7 dB under at Drive 5, 4 dB under at Drive 10. Aliasing on a 5 kHz sine at full Drive is about the same as the Sine Shaper on the same bench (60 vs 64 dB down). If it goes into the plugin, it must still pass character-check's stricter aliasing limit. Listening file: Desktop → rubbish Test files → `Own distortion models (bass F2, Drive 0 to 10)` → `3 Rectifier.wav`.
- **Rectifier added to the plugin as Character 6** (owner: "Add it to the plugin"). New `Source/dsp/RectifierModel` (same design as the bench version: Drive maps onto 6–36 dB of fuzz; Push adds 10 dB and flips a bit more). prd.md (Characters, Push), README and the distortion-dsp skill map updated. character-check: stable with extreme input, silence gives silence, a −40 dBFS note stays audible (+24.5 dB), aliasing −119 dB (Push off) and −121 dB (Push on), limit −90; costs 1.6% of one core. auval and pluginval (strictness 10, VST3 and AU) pass. DSP check: the new code allocates nothing and takes no locks. Saved sessions keep their Character. Old Character automation recorded in a DAW may shift, because the menu has one more entry; nothing has been shared yet, so this is harmless now.
- **Next:** owner tries it in Logic (testing note 12). Still open: CMake company name/code ("Rubbish"/"Rbsh") vs studio rules ("Idiot Audio"/"IdAu"), to raise with the owner.

## 2026-12-02 — Our own Characters: Tape, Console, Tube, Sine Shaper, Diode

**Later the same day: LFO section redesigned (plan only, no code)**
- prd.md updated with the owner's new LFO design:
  - **4 LFOs** (LFOs 1–3 on the bells, LFO 4 white and free, e.g. for Drive), all visible at once. Room is left in the layout for LFOs 5 and 6 in a later version.
  - **Drawn shapes, Serum-style**, each on its own display: click to add a point, drag to move, double-click to delete, drag a section's middle handle to bend it inwards/outwards, up to 32 points, Grid (Off/4/8/16/32) to snap, Undo (last 20 drawing changes).
  - Shape menu becomes **starting shapes** (Smooth, Triangle, Ramp up/down, Square). The **Curve knob is removed** (bending replaces it). Random wander becomes a **Draw / Random** switch.
  - Speed (Sync on) is renamed **Length**: how long one pass of the drawing lasts, 1/16T to 8 bars. Beat/bar lines show on the display.
  - Square shape is now allowed. Left out for now: LFOs 5–6, shape library, copying shapes between LFOs, freehand pencil drawing, redo.
- Old projects must open sounding the same (Curve becomes bends; Random wander becomes Random mode).

**Later the same day: new LFO section built** (commits `bb83d13`, `7d2711e` and the Bells-table tidy after them)
- **Engine:** LFOs now play a drawn shape (up to 32 points, each section bendable with a power curve, like Serum). LFO 4 added. Each LFO has Mode (Draw/Random) and Grid. Speed (Sync on) is now called Length. A changed drawing fades in over 30 ms so it never clicks.
- **Window** (now 1320×820, scales 80–180%): Twist strip on top; Bells table (Freq/Gain/Q) on the left; four LFO panels on the right. Each panel: drag handle, Undo, drawable display (beat/bar lines, Grid lines, moving dot), Mode, Shape, Grid, Sync, Unipolar, Length/Speed, Start, Smooth, Jitter, Offset, and a "→ connected to" line.
- **Rings:** drag an LFO's handle onto any of the 20 movable knobs; a ring in its colour shows how far it pushes the knob. Drag the ring to set the amount, right-click → Remove.
- **Old projects:** Shape + Curve become drawings that move the same way (Smooth within 1.4%, the rest within 1%); Random wander becomes Random mode.
- **Bug fixed on the way:** a ring at "0%" came back from the DAW as 0.0000015%, so the audio side was doing all 80 LFO-to-knob calculations all the time. Now anything under 0.05% counts as zero.
- **Checks:** new `tools/lfo-check` (40 checks: shapes, conversion of old projects, save/reopen, drawing edits, undo, click-free changes) all pass. auval passes; pluginval strictness 10 passes on VST3 and AU. Built and installed with no warnings. README screenshot updated.
- DSP check: processBlock and everything it calls still allocate nothing and take no locks (drawings arrive through a lock-free hand-over).

- **Rings reworked after owner feedback** ("I can't see where the modulation starts and ends"): rings are now thicker (knobs an LFO can move are drawn slightly smaller to make room), the bright arc covers the whole sweep, with a solid dot at the end you drag and a hollow dot at the other end (the knob's own position when Unipolar). Dragging now works *around* the knob: the solid dot follows the mouse. auval and pluginval pass.

- **Bug fixed: LFOs did nothing to Drive (owner: "I don't hear any changes when I drag the LFO around the Drive knob").** Only the three bells' knobs had ever been wired to the LFOs (left unfinished from the earlier version 3 work); the other 11 knobs showed rings but the audio ignored them. Now Drive, Clean Low, Low Cut, Low Peak, High Cut, High Peak, Filter Follow, Dynamics Restore, Spread, Mix and Output all move. How: a new `KnobModulator` glides each knob (50 ms) and adds the LFO; the audio is processed in 32-sample pieces so the moved values update often; each block's own glide is now 2 ms so fast LFOs aren't blurred. New `tools/mod-check` plays a note through the whole plugin: LFO on Drive swings the level 13 dB, Output 21 dB, Mix 9 dB, with no clicks (largest sample step identical to Drive held at full). lfo-check, auval and pluginval (strictness 10, VST3 and AU) pass. DSP check: still no allocation or locks in processBlock.
  - Note for listening: with Auto Gain on (the default), Rubbish evens out the volume, so an LFO on Drive is heard mostly as the sound getting dirtier and cleaner, not louder and quieter.

- **Owner's three ring to-dos built** (testing notes 5–7):
  - **Right-click anywhere on a knob** (the knob, its name, its value or its rings) opens a menu with, for each LFO on it, **Bypass** and **Remove**. A real right-click is needed, because Ctrl-drag still means fine adjustment.
  - **Bypass** keeps the ring's amount, turns the ring grey and stops that LFO moving that knob; the LFO panel's connections line says "(bypassed)". Saved with the project, not a DAW parameter (stored with the connection list the owner already approved). Fades over 50 ms, so it never clicks. Added to prd.md.
  - **Ring dragging is up/down again**: one motion from +100% through 0% to −100% (about 150 px per 100%, Shift for fine).
  - Checks: mod-check shows a bypassed LFO on Drive sounds identical to no LFO, and switching bypass on mid-sweep adds no click. auval passes; pluginval strictness 10 passes (VST3 with window tests, VST3 and AU without). DSP check: processBlock only reads one more lock-free value per ring; no allocation or locks.

- **Knob dot is now the LFO handle** (owner, testing note 8): with one LFO on a knob, pull the knob's own dot up/down to set the amount; everywhere else on the knob (rings included) turns the knob. With two or more LFOs, grab each ring (owner's choice). auval and pluginval (strictness 10) pass.
- **Notch rows: Move and Rate added** (owner chose the "hybrid", testing note 9). Move is the LFO n → Bell n Freq ring amount; Rate is LFO n's Length (Sync on) or Speed (Sync off). They're the same parameters, so no new IDs and old projects are unaffected. Bells table widened to 420 px; the LFO panels are a bit narrower (the Mode menu now reads "Dr…"; the new look will fix it). Mock-up updated too. auval and pluginval (strictness 10) pass.
- **Drive shown as 1–10** (testing note 10): display only, still 0–36 dB underneath (1 = 0 dB, 10 = 36 dB). Shows in the window and DAW automation; typing a number sets the dial, "dB" after it sets decibels. Mock-up has a volume-style wedge wrapped around the Drive knob (owner replaced printed 1–10 numbers with it); that part comes with the new look. Mock-up also lost the yellow value line on knobs (owner: "the knob white line indicator is enough"). auval and pluginval pass.
- **New look built** (owner: "build it"; testing note 11). New: `RubbishLookAndFeel` (knobs, stomp switches with LED, menus, popups, tooltips), `RingedKnobLookAndFeel` now on top of it (plus Drive's volume wedge), `PanelStyle` (worn metal, screws, masking-tape titles, display glass), `WindowDressing` (grime background, header, hazard stripe), `RubbishFonts` + `RubbishPalette`. Fonts downloaded from github.com/google/fonts with the owner's OK and bundled (Rubik Dirt and Space Mono: SIL OFL; Permanent Marker: Apache 2.0; licences in Resources/fonts; ~1.8 MB, Rubik Dirt alone 1.5 MB). Knob pointer and dot take the LFO's colour when one LFO is on a knob. Bells renamed Notches on screen and in DAW parameter names (IDs unchanged). Window is 50 px taller for the header (1320×870). prd.md updated (Look section; "custom artwork" removed from Out of Scope). Checks: lfo-check 40/40, mod-check unchanged, auval, pluginval strictness 10 with window tests on VST3 and AU all pass. README screenshot updated.
- **Owner asked for a full custom look.** This changes prd.md (custom artwork / branded look was Out of Scope); planning it with the owner before any code. Owner chose: grimy / trashy feel, I propose the branding, mock-up first. First mock-up (private): https://claude.ai/artifact/H1kfAsKsshyCEX1AaeBoCV (whole window + parts board). Proposed: dirty charcoal metal panels with screws, masking-tape panel names, hazard-yellow accents and stripe, black rubber knobs with chalk pointers, CRT-style displays; fonts Rubik Dirt (logo), Permanent Marker (tape labels), Space Mono (values). Fonts are free (SIL Open Font License) but would be bundled in the plugin, so that needs the owner's OK. prd.md not changed until the look is agreed.

**Decision (owner, 2026-12-02)**
- Bypass is per ring (one LFO on one knob), keeps its amount and shows grey. Remove and Bypass live in a right-click menu on the whole knob.
- One LFO on a knob: its handle is the knob's dot. Two or more: grab the rings.
- UI: go for a full custom Idiot Audio look (to be planned).
- Notches keep LFOs 1–3 built in (hybrid): each notch row gets Move and Rate shortcuts for its own LFO.
- Rename "bells" to "notches" (Notch 1–3, NOTCHES panel). Done in the mock-up; the plugin's visible names change when the new look is built. Hidden parameter IDs stay the same so saved projects still open.
- Approved: drawn shapes and the LFO connection list are saved with the project but aren't DAW parameters, so they pass between the window and the audio outside the parameter system (like the Twist display's live bell positions). Noted in CLAUDE.md.

**Open questions**
- Adding LFOs 5 and 6 later: the panels share the row equally, so the window will need to get wider (no redesign).
- Not yet tried in Logic by ear or by hand: drawing with the mouse, dragging handles onto knobs, ring dragging.

**Next**
- Owner: quit and reopen Logic. Try drawing on an LFO, loading shapes, Grid, Undo, dragging LFO 4 onto Drive and setting the ring.

**What changed**
- Owner chose to drop the Decapitator-modelled Characters (Heavy, Edge, Grit) and go back to the original Tape, Console and Tube, plus the Sine Shaper and Diode from the test bench, all brought up to industry standard with "analog memory".
- New code: one class per Character (`Source/dsp/TapeModel`, `ConsoleModel`, `TubeModel`, `SineShaperModel`, `DiodeModel`), a per-channel `CharacterBank`, and helpers in `ModelHelpers.h`. `CharacterVoicing` and `Waveshapers` removed.
  - Tape: tanh plus bloom (output-level envelope eases drive ~3 dB max) and highs that soften with Drive (30 kHz → ~9 kHz). Push blends in a hard knee and darkens further.
  - Console: the v1 cubic knee, plus a transformer stage that saturates the lows (<150 Hz) first. Push: earlier knee, more transformer.
  - Tube: the v1 biased tanh, plus grid clamping (peaks charge the coupling cap in proportion to overshoot, 10 ms in / 100 ms out). Sustained loud notes get much thicker (2nd harmonic −20 → −12 dB at Drive 30). Push: more lopsided, harder clamp.
  - Sine Shaper: the bench version the owner kept (wide). Push adds 6 dB of folding, not 20, to stay alias-free.
  - Diode: the circuit model from the bench, with a guard so extreme input can't overflow the solver. Push: sharper corners.
- Every curve now uses first-order antiderivative antialiasing, and the distortion stage went from 4x to 8x oversampling. On a 5 kHz note at full Drive, the worst alias tone went from −28…−78 dB to −96…−121 dB. CPU: Diode ~7% of a core in stereo, the others 0.6–3%.
- Old projects: Synth → Diode; Heavy → Tube, Edge → Console, Grit → Tube.
- New `tools/character-check/` (tests the plugin's own Character code). The bench can render the plugin's Characters. prd.md, README, case-study note, screenshot and the distortion-dsp skill's code map updated.
- Built and installed with no warnings; **auval passed**.
- **pluginval installed** (v1.0.4, Tracktion's signed and notarised release, in `~/Applications/pluginval.app`). At **strictness 10, VST3 and AU both pass** with no failures (logs in `build/pluginval/`). The AU prints one harmless warning, "Current program is -1", because Rubbish has no built-in presets. Run: `~/Applications/pluginval.app/Contents/MacOS/pluginval --strictness-level 10 --validate-in-process ~/Library/Audio/Plug-Ins/VST3/Rubbish.vst3`.
- Listening files: Desktop → rubbish Test files → `New Characters (bass F2, Drive 0 to 10)`: each Character with Push off and on, loudness-matched to P and P + Punish.

- GitHub: the README now lists the five Characters, 8x anti-aliasing and the pluginval pass; the screenshot shows Tube. All pushed.

**Decisions (owner)**
- Depth: "analog memory" (not plain fixed curves, not full circuit models). Push = +20 dB and harder. Sine Shaper and Diode added as Characters 4 and 5.

**Open questions**
- Character automation lanes in old projects may land on different Characters (the list changed again).
- With Push on, Tape, Console and Diode reach their ceiling early, so Drive does little in the upper half.
- DSP check: processBlock and everything it calls still allocate nothing and take no locks. The banks are sized in prepare; switching Character only resets the incoming model's state.

**Next**
- Owner: quit and reopen Logic, try all five Characters on bass and drums, Push off and on, and listen to the files above.

## 2026-11-27 — Hunting P's "fizz and phaser"

**What changed**
- No code changes. Owner described what P has that Grit lacks: a high fizz plus a pitch-wobble/phaser feel that comes forward in the last quarter of the Drive range (and Decapitator's Output drops automatically as Drive rises; Rubbish's Auto Gain already does that internally).
- Found two candidates in the recordings (details in `decapitator-analysis.md`, testing note 8):
  1. P **aliases** at high Drive: harmonics fold back as out-of-tune high tones, which move against the pitch and can sound phaser-like. Rubbish deliberately prevents this (prd.md: no audible aliasing).
  2. While Drive is **moving**, P adds a 7–10 Hz flutter around every harmonic, which stops when the knob is still.
- The owner moved the recordings into the Desktop folder "rubbish Test files".

**Open questions**
- Which of the two the owner hears: test by holding P's Drive still at 8–9.
- If it's aliasing: matching it conflicts with prd.md, so it would need the owner's decision (e.g. an option, or accept the difference).

- Owner test result: with P's Drive held still the high fizz stays (fits aliasing); the phase effect only happens while turning the knob and sounds like "a narrow accentuated notch sweeping up the spectrum". Not yet explained.
- Owner asked for a research skill on distortion DSP (academic papers and engineering practice), built in a fresh session.
- **Research skill built** (no code changes, not committed): `.claude/skills/distortion-dsp/`. It holds cited notes on curve shape vs harmonics, tube/tape memory effects, aliasing and oversampling, smoothing, circuit modelling, how other saturators are documented, a measurement cookbook, and a source list. Future sessions load it automatically when working on Characters, Drive, aliasing or matching Decapitator.
  - Best explanation for P's sweeping notch: curves with a sharp bend or a lopsided bias make particular harmonics cancel out at particular Drive settings, and that gap climbs the harmonics as Drive rises, so it is only noticeable while the knob moves. The 7–10 Hz flutter looks like P updating Drive in steps (copying that would break prd.md's "never zips" rule).
  - Tests for each cause are in `.claude/skills/distortion-dsp/references/rubbish-grit-vs-p.md`.
- **Harmonics-vs-Drive map done** (no code changes): P's sweeping notch is confirmed as gaps in its harmonics that climb as Drive rises (on a 175 Hz note, through about 3–5 kHz between Drive 4.7 and 6). Grit's gaps stop moving from about Drive 6, because its lopsidedness is capped in step with the signal, so its tone freezes. Data and pictures are in `measurements/harmonic-map-*`; details are in `decapitator-analysis.md`.
  - Open question for the owner: retune how Grit's lopsidedness follows Drive (it touches the safeguard that stops quiet notes going silent, and Tube/Heavy use the same mechanism).
- **Tried the retune offline (owner said yes):** a computer search found Grit numbers that match P's main harmonics better and make its gaps move between Drive 3.5 and 7. But above about Drive 8, where the owner hears P's effect, Grit's tone still freezes, whatever the numbers. Likely reason: P's wave keeps getting sharper corners, and Grit's rounded curve can't. Nothing was changed in the plugin. Details are in `decapitator-analysis.md`.
  - Owner chose to try a new design. Tried a hard ceiling (sharp corners) after Grit's curve, offline. It is no clear improvement on paper either. Made loudness-matched listening files of the same bass swept through P and three Grit versions: Desktop → rubbish Test files → `Grit candidates (bass F2, Drive 0 to 10)`. Owner picked **3 Grit retuned** by ear.
- **Grit retuned in the plugin** (`Source/dsp/CharacterVoicing.cpp`): new numbers, plus two new per-Character settings (how the lopsidedness limit and the knee change across Drive). They are zero for Tape, Tube, Heavy and Edge, so those sound exactly as before. Checked offline: never silent (better than before), no extra aliasing. Built, installed, no warnings, **auval passed**. Not committed.
  - To hear it: quit and reopen Logic, play the bass through Grit and sweep Drive, especially the top half (Rubbish Drive 18–36 dB).

- **New direction (owner, end of day):** design Rubbish's own distortion modes from DSP knowledge and industry practice instead of only copying Decapitator. Owner likes sine shapers (as in Massive) and Serum's diode. New modes aren't in prd.md, so agree them with the owner and add them to prd.md before coding.
  - Workflow agreed: try models one at a time as offline listening files, keep the ones the owner likes, compare quality against Decapitator P.
  - Offline test bench added: `tools/distortion-bench/bench.cpp` (no plugin code). It runs the dry bass through a model with Drive swept 0→10 like the P recording, 8x oversampled, then matches loudness to P window by window. Build: `clang++ -std=c++17 -O3 -o bench bench.cpp`; run: `./bench <model> "Clean bass F2.wav" "P sweep bass F2.wav" out.wav 7.9` (+7.9 dB undoes the Logic faders).
  - **Model 1, Sine Shaper** (Massive-style wavefolder: sin of the driven signal, with antialiasing): gentle warmth at Drive 0 (about P's level), one fold by mid-Drive, two folds each side at 10, much brighter and more metallic than P at the top. File: Desktop → rubbish Test files → `Own distortion models (bass F2, Drive 0 to 10)` → `1 Sine Shaper.wav` next to `0 Decapitator P (reference).wav`.
  - Owner heard subtle crackling at the sides of the stereo field. Two causes, measured on the side (L−R) signal: (1) the bench's volume matching jumped in 10 ms steps (a test-bench bug; now glides sample by sample), and (2) folding left and right separately blows small L/R differences in the bass up into loud, edgy side content at high Drive (sides as loud as the centre from Drive ~7). Re-rendered `1 Sine Shaper.wav` with the fix, plus `1b Sine Shaper (centre-folded).wav`: only the centre is folded and the sides stay as clean as the dry bass. Setting `STEREO=centre` on the bench does this.
  - Worth remembering for the plugin: any strong folding Character would need the same stereo care (how Spread treats it is a prd question). **Owner kept 1 (wide, left and right folded separately), not 1b.**
- **Model 2, Diode** (Serum-style): the real diode-clipper circuit (resistor into a capacitor with two silicon diodes across it), solved sample by sample at 8x. Squarer and thicker than P at the top, less bright than the Sine Shaper. File `2 Diode.wav`. Its sides get spikier than P's at Drive 9–10, so it may crackle slightly at the top (a centre-only version wasn't rendered yet). Not yet judged: the owner wants to try the Sine Shaper in Logic first.
- Owner asked to add the Sine Shaper to the plugin (not started), after pushing everything to GitHub.
- **GitHub portfolio:** the repo (github.com/maghnuisin/Rubbish) is now public, with topics and a README. For a data-analysis job application, added:
  - `analysis/`: a reproducible Python pipeline (NumPy/SciPy/matplotlib, own `.venv`). It measures P's harmonics from three recordings (stored as FLAC in `analysis/data/`), renders every Grit version from git history through a NumPy copy of Grit, and scores each one. Validated: it reproduces the earlier P maps within 0.1 dB and the v2 Grit map within 0.06 dB.
  - `docs/case-study.md`: one-page write-up with charts.
  - `tools/screenshot/`: a small separate build that saves the plugin window as a PNG (the README image). The plugin's own build is untouched.
  - **New finding (open):** current Grit (v3) is much cleaner than P below Decapitator Drive 2: its 2nd harmonic is up to ~15 dB lower and total distortion is 1–3% vs P's 6–10%. v1 matched that range best. Worth a listen and possibly a retune.

**Next**
- Start the own-distortion-modes experiments: research sine shapers and diode-style curves (distortion-dsp skill), make offline listening files for the owner, then update prd.md with the chosen modes.
- ~~Run the "harmonics vs Drive" map~~ Done the same day (below).
- Then: decide on aliasing-style fizz vs prd.md, and investigate P's sweeping notch while Drive moves.

## 2026-11-26 — New Characters built into the code

**What changed**
- Version 3 (Twist + LFO section) is mid-build. The half-finished LFO work was saved as a git checkpoint first (commit `4759f7e`).
- Code (commit `66222b3`):
  - Characters are now **Tape, Tube, Heavy, Edge, Grit** (modelled on Decapitator A, T, E, N, P). Console and Synth are gone. Character is still a dropdown.
  - Each Character's curve was fitted to the Decapitator measurements and changes as Drive turns, not just in level.
  - **Push** adds +20 dB *and* a harder curve.
  - Old projects open on the nearest new Character: Console → Edge, Synth → Heavy.
  - Changing Drive, Push or Character glides or crossfades, so nothing clicks.
- Offline checks:
  - Each Character's sine sweep follows its Decapitator curve.
  - No Character goes silent at any input level or Drive (Tube, Heavy and Grit cap their bias below the signal's own peak).
  - No NaNs, and no clicks when switching mid-note.
- `prd.md`, `testing-notes.md` and `decapitator-analysis.md` updated; the analysis has a "Rubbish fit" table to check future changes against.
- **Built and installed:** no code warnings; AU and VST3 installed; **auval passed**.
- Added `Build Rubbish.command`: double-click to build, install and run auval (output goes to `build/build-output.txt`).

**Decisions**
- Owner confirmed removing Console and Synth, even though the 18 Nov notes called them the favourite "full and fat" sound with Push.

**How building works**
- Claude Code on the Mac (in this folder) builds and installs directly, so the owner just reopens Logic.
- Cloud sessions can't build Mac plugins; they open `Build Rubbish.command` instead.

**Open questions**
- Known gaps vs Decapitator, to judge by ear: Tube and Grit fold over only gently at the top with Push; Heavy + Push tops out lower; no mode is as dark on top as Decapitator.
- With Auto Gain off, hard-driven Grit (and to a lesser extent Edge) comes out quieter.
- In old projects, DAW automation lanes for Character may land on different modes (the list went from 4 to 5 entries).

**Later the same day: listening test, Grit vs Decapitator P**
- Owner: all Characters lack grit near full Drive compared with the real Decapitator. Focused on Grit vs P with Push off.
- Owner's "no knobs turned" recordings looked very different. Found why in Logic: the sine reaches the plugins at about −13 dBFS (the recordings were post-fader, so they looked 8 dB quieter). At that level Grit at Drive 0 measures exactly what the owner recorded (18%), vs P's 6%.
- Claude recorded P at Drive 0–10 in Logic (Desktop: `P test drive 0…10.wav`) and compared Grit at the same level. Table in `decapitator-analysis.md`. Grit is too dirty and buzzy at low Drive, and at high Drive it levels off and stays even-sided while P keeps getting dirtier and very lopsided (huge 2nd harmonic).
- Root cause: the Characters were fitted at about −22 dBFS and to total distortion only, not to the harmonic mix or to louder inputs.
- At the owner's request, also swept P's Drive continuously (automation 0 → 10 in Logic, bounced) and Grit the same way offline; data every 0.1 Drive in `measurements/`. P has a hollow "turnover" around Drive 3–4.5, then shoots up and turns very lopsided; Grit is smooth, hollow through the middle and flat after 7.
- Also swept P with Punish on vs Grit with Push on (data in `measurements/`). P + Punish peaks ~73% at Drive 7 then folds back to ~48% and changes colour; Grit + Push is stuck at 41–48% whatever the Drive, so Drive is nearly dead with Push on.
- Logic project left as it was (automation undone, Decapitator bypassed with Drive 10 / Punish on, Rubbish on, Tape, Event List closed). Not saved.

- **Grit refitted** (`Source/dsp/CharacterVoicing.cpp`, numbers only, same curve design) by a computer search against the P sweeps. Now follows P closely with Push off across 0–10 and with Push up to about Drive 8.5; with Push at 9–10 it stays ~70% where P eases to ~50%. Never silent from −40 to 0 dBFS. Built, installed, no code warnings, **auval passed**.
- Open question for the owner: prd.md says Push adds "more odd harmonics" and Grit "folds over" at the top; the measured P + Punish is actually more even/lopsided, and the new Grit follows that, with only a weak fold-over.

- Owner listened to the refitted Grit: "Still not as gritty, dirty. There is more harmonics in the P version that we are not matching. There is something happening that we are missing."

- Full-spectrum check of P vs new Grit (details in `decapitator-analysis.md`): on a steady low sine they're close; the real gap is P's brighter upper-harmonic tail at Drive 4.5–7.5 (15–20 dB more above ~750 Hz). Sweep "noise" is Decapitator reacting to automation, not its steady sound. Loudness isn't the cause. Untested: higher notes / real bass (possible tone shaping before the clipper).

- Owner chose to record more P. Claude recorded P (Punish off) in Logic with Drive automated 0→10 on 175 / 700 / 2800 Hz notes and on a Massive bass preset (Analog Classique 1, F2), plus the dry bass. Files on the Desktop; Logic restored and not saved.
  - P treats every note the same (no hidden tone shaping). On the bass the gap was again P's brighter top end at Drive 3–8.
  - Cause: P's curve has a definite bend point, so it makes high harmonics even at moderate Drive; Grit's curve is perfectly smooth.
- **Grit refitted again** (numbers only, same curve design), now also matching P's upper harmonics. From Drive 4.5 up the top end follows P, Push off and on; Push now eases off a little at the top like Punish. Never silent; built, installed, no warnings, **auval passed**.
  - Side effect: a faint extra buzz at Drive 0–2.5, because Grit's lopsidedness limit follows the level with a short release and wobbles on low notes. A slower follower (about 2 s) fixes most of it in the model, but that changes how the plugin works (Tube and Heavy use it too), so it needs the owner's OK.

- Owner listened: "the distortion is unchanged to my ears… no closer to P". Claude made loudness-matched files of the same bass through P, old Grit and new Grit (Desktop: "Grit vs P listening test"). Measured on those files, P and new Grit are close in harmonics, top end, how raspy each cycle is, and lopsidedness, so these steady-sweep measurements can't see what the owner hears.

**Next**
- Owner: say whether 1 P vs 3 new Grit in the listening-test files sound clearly different (then something in the distortion itself is still missing), or whether the difference only shows in Logic (then check settings: Punish on, Drive match, loudness, Twist).
- Slower level follower for the low-Drive buzz: on hold until the above is settled.
- (Done:) record P with higher notes and a real bass.
- (Earlier:) Find what P has that Grit lacks: compare full spectra (harmonics well above H5, non-harmonic noise/crackle, any movement over time) using the Desktop recordings and `measurements/`.
- (Was:) Owner listening test: new Grit vs Decapitator P, Push off then on, especially Drive 7–10 (Rubbish 25–36 dB). Quit and reopen Logic first.
- If Grit is approved, measure and refit Tape (A), Tube (T), Heavy (E) and Edge (N) the same way (gentler and warmer at low Drive, dirtier and more lopsided at high Drive), at the real Logic level. Then measure the other Characters the same way.
- Then continue version 3 stage 2 (the LFO section UI).
