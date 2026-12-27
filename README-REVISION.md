# QuickMenu V1.8 revision preview

This is a source patch package for the existing SoH QuickMenu V1.8 build workflow. Apply with the included apply.py to a compatible SoH checkout using the existing build scripts. No executable is included.

Pages switch directly with L2 (map) and R2 (music), with a centered 180 ms zoom/fade. Map availability remains dungeon-dependent. Only the three configurable menu, map and music bindings remain.

The preview HTML is a separate visual prototype. Its playback cues and save sound are simulated. The game source uses its own audio and song systems. The source has passed the included 24 local tests, but a full SoH build and in-game verification have not been performed. In particular, verify the HUD binding feedback, heart-quarter colors and save-open sound against the target game build.

The save prompt has no border, title or bottom action hint. Native HUD buttons are drawn once and cancel returns to the previous page.
