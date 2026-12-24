# VOXPAINT 0.2.0 • ALPHA 02

Close the DAW before updating. Install the entire Windows .vst3 bundle in the VST3 directory. On macOS extract the inner ZIP and use Install.command. See installer/macos/README.md. This test build is not notarized. Activation uses the existing DISSONANCE key or installed licence.

1. Drop a mono or stereo WAV or use OPEN. OPEN appends. Drop onto a free time range to leave a gap. CAPTURE records mixer input until pressed again or STOP. It appends at the end. One timeline rate, 8–192 kHz, up to 12 million frames including gaps, 256 clips and 256 regions.
2. Choose a brush and drag over the wave. The knobs edit that region. Double-click to reset a knob. BACKVERB can extend time before zero. DEMON switches between CLEAN and DARK. The other three brushes remain locked.
3. Wait for rendering, then PLAY. Seek on the ruler. WET toggles dry comparison. NORM adjusts the source peak before FX. SYNC replaces mixer input while the host plays, using project zero. Hosts that suspend processing while stopped may need their transport running for preview. Avoid doubling a second copy routed elsewhere.
4. SELECT a region or its lane, or use the clip bar at the bottom for source edits. Drag the middle to move, edges to trim. Seek inside the selected clip for SPLIT. ORDER sends the selected effect to the front or back of the chain. Effects spanning split clips remain timeline-based. Shift-drag in SELECT for an export range.
5. SETTINGS chooses 24-bit PCM or 32-bit float. WAV saves the wet mix. DRAG OUT prepares a file in Documents/VOXPAINT Exports. Drag READY WAV to the DAW. Choose whether the range extends for pre-tails. Check levels before PCM export.
6. SAVE writes a portable .dissonance file. OPEN restores it. DAW state also embeds uncompressed stereo audio, increasing project size. Keep a separate session backup. Active recordings must be stopped first. Recovery snapshots and external storage remain future work.

ALPHA QA requires actual DAW playback, session reopen and drop tests. The DSP uses JUCE Reverb and Signalsmith Stretch. Dependency notices ship in the build.
