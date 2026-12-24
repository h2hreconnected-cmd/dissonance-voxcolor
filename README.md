# DISSONANCE VOXPAINT — SPIZDIL EDITION

> **UI ALPHA 01 · source preview.** The plugin passes live input through unchanged. Drop one mono/stereo WAV (up to 12 million frames) from disk, choose BACKVERB or DEMON, then drag across the waveform. Click COMPACT to toggle lanes. Undo/Redo edits the region history. A new drop replaces the previous display and all regions. Only the waveform envelope is retained in memory. No playback, DSP, capture, persistence or export yet.

Build with CMake 3.22+ and a C++17 toolchain. Run `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, then `cmake --build build --config Release` and `ctest --test-dir build -C Release`. Configuration downloads JUCE 8.0.6. [Waveform reference](docs/design/matrix.webp).

## Product targets

**DISSONANCE VOXPAINT** is a visual vocal-effects workstation designed to run inside a DAW. Import audio into a unified timeline, paint effects on selected regions, audition the result, and export processed WAV audio back to the DAW.

**Repository:** [h2hreconnected-cmd/dissonance-voxcolor](https://github.com/h2hreconnected-cmd/dissonance-voxcolor)

## Platforms and intended hosts

| Platform | Target format | Intended DAW | Status |
| --- | --- | --- | --- |
| Windows x64 | VST3 | FL Studio | Planned |
| macOS | VST3 | FL Studio | Planned; validation required |
| macOS | AU | Logic Pro | Planned; validation required |

The intended technology stack is C++ / JUCE / CMake, with a shared cross-platform DSP/UI codebase. No specific host or OS version is claimed compatible until tested. A macOS installer and a Windows installer/package are planned, not yet available.

## Approved design standard

The **VOX MATRIX WAVEFORM STANDARD v1.0** is the visual benchmark, based on the approved concept reference (see linked reference).

- Minimal, dark graphite-purple design; spacious, restrained controls rather than a crowded gothic/neon interface.
- Central, lively, horizontally scrollable **VOX MATRIX** rendered as a smooth, layered lavender/purple waveform with translucent nested contours. The displayed envelope must be driven by the *actual audio*, remain responsive to dynamics and transients, and should not turn into a generic jagged waveform.
- White playhead; readable timeline; zoom controls, Fit, horizontal scrollbar.
- Colour-coded effect regions with translucent coverage and dashed boundaries; all painted effects remain visible at once, including overlaps.
- **COMPACT** default view and expandable **LAYERS** view with independent effect lanes (not separate source-audio tracks). Selected regions are emphasized.
- Five compact, colour-accented effector cards at the top. The selected effector opens its controls in the bottom panel.
- Proportional UI scaling; consistent controls and delayed tooltips (350 ms target).
- Main editing tools: **SELECT** and **PAINT**. Region move/resize/delete, undo/redo, and independent region parameters are part of the intended workflow.

**Important:** These are approved UX/design targets, not a claim that a functioning renderer exists. Compare the renderer with the reference during visual QA.

## Audio workflow

### Drag In

- An instance can be placed on an **empty mixer channel** and used as an audio-editing workspace.
- Import audio fragments into one continuous time-based matrix; **no forced separate tab per acapella**.
- Preserve each fragment's arrangement and silent gaps.
- **Source audio fragments must not overlap.** Painted effect regions *may* overlap.
- SELECT editing: move, trim, split, and delete fragments.
- PAINT editing: paint effect regions, adjust boundaries and their individual settings.
- When source fragments move, painted regions attached to them should follow; exact edge-case semantics remain to be tested.

Direct mouse drag-and-drop from the DAW Playlist is a **host-integration goal**, subject to testing; a file-based import fallback may be required.

### Manual Capture

- **Manual Capture / Stop Capture** only.
- Capture the audio arriving at the plugin's input; placing it after other effects captures their processed output.
- Preserve host timeline positioning and gaps when host transport information is available.
- Ordinary VST3 plugins generally cannot independently enumerate and load arbitrary Playlist clips on opening; **automatic Playlist import is an investigation item, not a promised feature**.

### Playback and monitoring

- **Internal Play:** preview audio and painted processing within VOXPAINT while the host transport is stopped, where the host audio-processing model permits it.
- **Host Sync:** synchronize playback/preview to the DAW timeline.
- The monitor/output routing must avoid double playback of the dry original and preview signal. Exact host behaviour is subject to testing.

### Normalize

- Non-destructive **Normalize** option, OFF by default.
- Target: peak normalization to 0 dBFS **before** the paint FX chain; the post-FX signal is not guaranteed to remain at 0 dBFS.
- Display should react to normalized envelope; preserve session state and undo/redo.

## FX engine — ALPHA 01 scope

| Effector | Design status | ALPHA 01 scope |
| --- | --- | --- |
| **BACKVERB** | Approved concept | Implement |
| **STUFFERVOX** | Deferred | Visible, locked |
| **THROWVOX** | Deferred | Visible, locked |
| **DEMON** | Approved concept | Implement |
| **OCTAVE UP** | Deferred | Visible, locked |

Locked effectors are non-interactive and must not process audio; show a brief future-update tooltip.

### BACKVERB

Reverse-reverb treatment that rises **before** the painted vocal phrase. The original vocal remains available with **adjustable Dry/Wet**, rather than being permanently replaced. Designed to export its pre-tail correctly where sufficient leading timeline exists.

Proposed (not yet DSP-validated) controls:

| Control | Proposed range | Proposed initial value |
| --- | --- | --- |
| Mix / Dry-Wet | 0–100% | 50% |
| Size | 0–100% | 70% |
| Decay | 0.1–10 s | 1.5 s |
| Pre-delay | 0–250 ms | 0 ms |
| HPF | 20–2,000 Hz | 150 Hz |
| LPF | 1,000–20,000 Hz | 8,000 Hz |

Suggested starting DSP approach: reverse the selected signal, apply reverb, then reverse the resulting wet signal and position it ahead of the source. Exact boundary, latency, loudness and pre-roll semantics require prototyping.

### DEMON

Pitch/formant voice transformation with two user-approved characters:

- **CLEAN:** deep but comparatively natural and intelligible voice.
- **DARK:** aggressive, distorted demon-style voice with stronger timbral processing.

Proposed (not yet DSP-validated) controls:

| Control | Proposed range | Proposed initial value |
| --- | --- | --- |
| Pitch | −24 to 0 semitones | −12 st |
| Formant | −12 to +12 semitones | −4 st |
| Drive | 0–100% | 15% |
| Depth | 0–100% | 30% |
| Mix | 0–100% | 100% |

`Depth` is a **proposal** for a supplemental low-voice layer, not a finalised DSP behaviour. Preserve source duration where possible and smooth effect boundaries.

### Region processing order

- Paint regions with individual parameters, including multiple effects on the same time range.
- Sequential processing in the order regions were painted is the approved starting rule.
- Reordering in **LAYERS** is intended; deterministic behaviour for overlapping regions and tails must be specified and tested.
- Effect tails should be visually distinct from actively painted areas.

## Export — Drag Out

- Export **the entire matrix or a selected segment**.
- **WAV output format is chosen in Settings**, not hard-coded.
- Export UI offers a **choice of including or trimming effect tails**; applies also to reverse pre-tails.
- The rendered export must preserve intentional timeline gaps and follow the playback DSP path.
- Drag Out to the DAW is a host-specific integration target; WAV export to disk is the fallback until verified.

## Saving and recovery

The approved editable session extension is **`.dissonance`**.

- **Hybrid Save System:** keep audio assets in managed session storage and store metadata/state references in DAW plugin state.
- A portable `.dissonance` session bundles the media and editing state for transfer/archival; internal structure and compression are not final.
- Persist clip positions, gaps, painted regions, region parameters, FX order, Normalize setting, and relevant timeline/UI state.
- Restore sessions when re-opening the DAW project; handle missing media explicitly.
- Planned: automatic recovery snapshots, session Save/Save As/Open, integrity checks.
- Embedding large audio assets directly in a DAW project is optional and subject to host size/performance testing; **no promise of self-contained FLP restoration until tested**.

## About / credits

The **ABOUT** window is planned to follow the DISSONANCE family aesthetic (wordmark, prominent centered cat mascot, version/build, developer and testers area, licence status, and links). Its final credits, exact tester list, licence wording and cat artwork **are not yet approved for VOXPAINT**. Do not automatically copy other products' credits.

The plugin is intended to reuse the existing DISSONANCE licensing system, subject to integration and legal/technical checks. Do not publish production keys or private activation details.

## Roadmap (in progress)

1. **Design lock:** commit approved waveform reference, final UI states and ABOUT mock-up.
2. **UI Alpha:** JUCE UI shell, selectable tools, timeline, live waveform renderer, compact/layers and region interaction.
3. **Core Engine:** file import, manual capture, host timing, internal preview and host sync.
4. **DSP Alpha:** BACKVERB and DEMON (CLEAN/DARK), sequential processing and tails.
5. **Save / Export:** hybrid `.dissonance` sessions, restore/recovery, WAV render and Drag Out integration.
6. **QA Windows:** verify behaviour in FL Studio, UI scaling, performance and stability.
7. **QA macOS:** VST3 FL Studio and AU Logic Pro validation; installer and cancellation/error handling.
8. Unlock other effectors in later releases only after separate specification and QA.

## Repository and branches

- `main` — common source, approved specifications and reviewed releases.
- `develop` — proposed integration branch (create only when development begins).
- `macos-preview` — proposed macOS build/test branch. **Keep the DSP and GUI code shared**; platform-specific packaging and compatibility fixes should not fork the product.

## Project status

**UI prototype in development.** DAW validation pending.

---

*DISSONANCE VOXPAINT — SPIZDIL EDITION. Specification assembled from the approved design and product decisions; proposed engineering parameters are explicitly marked as provisional.*
