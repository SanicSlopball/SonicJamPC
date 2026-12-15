# Sonic Jam (USA) notes

Place `Sonic Jam (USA).cue/.bin` in `discs/` and the JP v1.01 BIOS at `bios/saturn_jp.bin`
(neither is included). Build with `.\build.ps1`, run `.\games\sonicjam\play.ps1`.

## Changed (verified headless on the CPU compositor only)
- vdp1.c / vdp2.c / saturn.h: VDP1 8bpp framebuffer mode (TVMR bit 0), used by the 640x448
  title/options menus, plus correct default system clip (1023 wide in 8bpp, 511 high in
  double-density). Fixes the missing/clipped menu text.
- vdp2.c: RBG0 rotation parameter set B and the per-dot A/B selection (RPMD: A, B, coefficient, window), plus
  coefficient-supplied line colour (KTCTL bit 4), per Ymir. Sonic World's sky is parameter set B inside a
  window; verified on a state captured from your build (blue sky with clouds renders).
- vdp1.c: no interpolated frames while the 8bpp framebuffer mode is active.

## Sonic World 16:9 (software compositor; Vulkan is also ported, see NOTES)
- widescreen.c: active only while the Sonic World engine DMAs its HWRAM command list (0x060E7000 -> VDP1 VRAM).
  Menus, museum sections and all other screens stay 4:3. `SATURN_NOWIDE=1` disables it.
- While active, the six `mov #80,r12;shll r12` projection/outcode sites in the game's code are patched to 100
  (half-width 200 -> 400x224), so objects are projected and culled for the wider view; patch is reverted when leaving.
- VDP1 sys/user clip 319 -> 399; VDP2 output 400 wide; RBG0 sky and windows extend into the margins;
  NBG HUD layers stay in the original 320 area (centered); window presents at 16:9.
- Verified headlessly on a captured Sonic World state; not yet played live on Windows.

## Widescreen margin fix (found from a user video + log)
The game erases only a 320-wide VDP1 window each frame, so the 80 extra columns were never cleared (old polygons piled up
at the right edge) and the Vulkan resolution-scaling safety check (`safe`) failed in widescreen, so internal scale
1080p/4K had no effect. vdp1.c now widens that erase window to 400 while Sonic World is active. 8bpp menu frames are
not supersampled.

## Vulkan renderer (default renderer)
Ported: 8bpp VDP1 framebuffer (vdp1.comp, SATURN_VDP1_FB8 op flag, host tile binning), 8bpp sprite read
(vdp2.comp), RBG0 parameter set B + RPMD selection + rotation window (the sky), coefficient-supplied line colour,
Sonic World 16:9 (400-wide output, margins, 16:9 present) and `SATURN_NOWIDE`.
Checked WITHOUT a GPU or glslc (not available where this was written):
- `tools/glsl_shim/` translates the shaders to C++ and runs them per pixel on a saved state.
  vdp2.comp vs the software compositor: Sonic World 400x224, 98.8% of pixels within 24/255 of the CPU result
  (remaining differences are scattered sky texels from float vs fixed-point rotation); 8bpp title menu: identical.
- vdp1.comp 8bpp draws the menu glyphs but samples one texel row lower than the CPU rasteriser in
  interlaced field-select mode (not resolved; the 16bpp path has the same offset).
- All five shaders compile with glslangValidator (Vulkan 1.1 SPIR-V); the release build ships them precompiled.
- Not handled: 8bpp with the enhanced-geometry (internal scale >1) mode, per-dot rotation coefficients in the margins.
Use `SATURN_RENDERER=software` (play.sh / play.ps1) to fall back to the CPU compositor.

## Not done / unverified
- HUD is not re-anchored to the screen edges.

## Diagnostics
Press F9 in saturnwin to write `saturn_state_<field>.bin` (about 6 MB) in the working directory --
useful for capturing the state of a frame that renders wrong.

## Ring offset, menu seams, VSync (latest)
- Rings were drawn 40 px left of their shadows: the billboard projector at 0x06046358 reads its half-width from a 16-bit pool constant at 0x060463A4 (160). Now patched to 200 with the other sites (log line `[widescreen] billboard centre patched`). Verified only that the patch applies headless; rings not on screen in the test states.
- Internal-resolution scaling now applies only in Sonic World; menus/museum render natively (avoids seams between abutting sprites). Untested on GPU.
- F1 > Display > VSync (default on, FIFO present); off = mailbox/immediate. Stored as `VSync` in the settings file.

## Museum hi-res crop
Museum screens run the VDP2 in 640/704-wide modes while the Sonic World engine is still resident, so widescreen stayed on and cropped them to their centre half. `g_ws_active` now also requires a 320-wide VDP2 mode. Verified only that Sonic World still renders 400 wide headless; museum screens not reproduced here.

## Cheats (F1 > Cheats)
Genesis work RAM lives at 0x060F0000 in HWRAM (Genesis $FF0000). `runner/src/cheats.c` identifies the running game by probing the resident game code (24 eight-byte probes, 18 needed) and writes rings ($FE20, flag $FE1D), lives ($FE12, flag $FE1C) and emeralds (S1/S2: $FE57 + list $FE58; S3K: word $FFB0 + flags $FFB2). Headless: `SATURN_CHEATS=rings,lives,emeralds`. Verified headless on the title attract demos of Sonic 1, Sonic 2 and Sonic 3 (detection switched correctly; HUD showed 99+ rings and x99 lives). NOT verified: the emerald writes in play (no special stage reached), Knuckles-in-Sonic-2 and Sonic 3 & Knuckles lock-on in actual play (detected by majority match; only the demo code images were sampled), the F1 Cheats tab on a real window.

## Special-stage emerald (VDP1 MSB-on)
The emerald on the special-stage results screen ("GOT 1 EMERALD") drew as a black blot with a blue rim.
Cause: neither VDP1 renderer implemented the MSB-on draw mode (CMDPMOD bit 15). An MSB-on command must only set
bit 15 of the dot already in the framebuffer (VDP2 reads it as the sprite shadow / window flag) and ignore colour
calculation; both renderers instead drew the command's own colour over the emerald.
- vdp1.c `put()`: MSB-on sets the top bit of the existing dot (8bpp: bit 7 of the dot byte); `fast_replace` now excludes it.
- vdp1.comp: the same rule in the compute shader (mesh still applies).
- tests/vdp1_msb_on.c: 14 checks (palette and RGB destinations, colour calculation ignored, transparent texels, mesh).
  The original code fails 8 of them; the translated vdp1.comp matches the CPU rasteriser exactly on the same lists.
Not yet confirmed on the real screen (no disc here): check the results screen after a special stage.

## Build fixes
- tools/build_runtime.ps1 (used by build.ps1 for saturnwin/saturnboot) and every core-linking test line in build.ps1
  were missing runner/src/widescreen.c and runner/src/cheats.c, so the links failed (ws_poll, cheats_poll ...).
