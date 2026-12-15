[README.md](https://github.com/user-attachments/files/36360372/README.md)
<p align="center">
  <img src="assets/saturnrecomp-logo.png" alt="SaturnRecomp" width="640">
</p>

# Sonic Jam — SaturnRecomp

**Sonic Jam** (Sega Saturn, 1997) running natively on Windows through **SaturnRecomp**, an experimental clean-room Saturn runtime. It adds a **16:9 widescreen Sonic World**, a **Vulkan renderer** with higher internal resolution, **frame interpolation up to 240 Hz** and **cheats** for the Mega Drive games in the collection.

The game runs on the real Saturn BIOS and its original code, through SaturnRecomp's SH-2 runtime. **No BIOS, disc image or game data is included.** You need your own dumps of both.

---

## Features

### Sonic World in 16:9
- **400×224 widescreen** while you explore Sonic World, instead of 320×224.
- **Objects are projected for the wider view.** The game's projection and culling sites are patched while Sonic World runs, and restored when you leave, so 3D objects, shadows and rings appear across the full width instead of being cut at the old edges.
- **The sky and backgrounds extend into the margins.** The rotating sky layer and the window effects cover the full width, and the extra columns are cleared every frame, so nothing piles up at the edges.
- **The HUD stays centred** in the original 320-pixel area.
- **Everything else stays 4:3.** Menus, the museum and the Mega Drive games keep their original shape. Set `SATURN_NOWIDE=1` to turn widescreen off.

### Rendering
- **Vulkan renderer (default)** with **internal-resolution scaling** in Sonic World (up to 1080p / 4K internal), anti-aliasing, model-edge supersampling and texture filtering. The CPU compositor is available as a fallback (`play_software.bat`).
- **Frame interpolation** with a 60–240 Hz target, plus **vsync** on or off.
- **Menu and sky fixes for Sonic Jam:**
  - The 640×448 title and options menus use VDP1's 8-bit framebuffer mode. This is now emulated, so the menu text is no longer missing or clipped.
  - Sonic World's sky uses the second rotation parameter set with per-dot selection, and now renders.
- **Special-stage emerald fix.** The emerald on the special-stage results screen used to draw as a black blot. The cause was VDP1's "MSB on" draw mode, which neither renderer implemented. Both now do (see [the fix](#the-special-stage-emerald-fix)).

### Cheats for the Mega Drive games (F1 > Cheats)
- **Rings, lives and Chaos Emeralds** for Sonic 1, Sonic 2 and Sonic 3 & Knuckles inside Sonic Jam.
- The running game is detected automatically by probing its resident code, and the switch between games happens on its own.
- Also available headless: `SATURN_CHEATS=rings,lives,emeralds`.

### Play and diagnostics
- **F1 settings panel** with Display, Graphics, Motion, Audio and Cheats tabs (Page Up / Page Down switch tabs). Settings persist in `runner/settings.ini`.
- **Keyboard and controller input**, pause (Space) and single-frame step (F).
- **F9 diagnostic state dump** (`saturn_state_<field>.bin`, about 6 MB) to capture a frame that renders wrong. It contains game memory, so share it only privately.

---

## Getting started (Windows)

1. Download the latest release and extract it.
2. Put your own dumps in place. The names must match `games/sonicjam/game.toml`:
   - `discs/Sonic Jam (USA).cue` with its `.bin` track file(s) (product MK-81079)
   - `bios/saturn_jp.bin` (Japanese Saturn BIOS v1.01)
3. Run `play.bat` for the Vulkan renderer, or `play_software.bat` for the CPU renderer.

`play.bat` saves everything the runtime prints to `play_log.txt`. Attach that file when you report a problem. A GPU with Vulkan 1.1 support and current drivers is required for the default renderer.

## Controls

| Saturn | Keyboard |
|---|---|
| D-pad | Arrow keys or W A S D |
| A / B / C | Z / X / C |
| X / Y / Z | R / T / Y |
| L / R | Q / E |
| Start | Enter |

| Key | Action |
|---|---|
| F1 | Settings panel (Display, Graphics, Motion, Audio, Cheats) |
| F2 | Frame interpolation on / off |
| F9 | Diagnostic state dump |
| Space / F | Pause / step one frame |
| Esc | Quit |

Controllers are supported through SDL2.

---

## The special-stage emerald fix

The emerald on the "GOT 1 EMERALD" screen came out as a black shape with a blue rim.

**Cause.** VDP1 has a draw mode called **MSB on** (bit 15 of `CMDPMOD`). A command in this mode doesn't draw its own colour. For every dot it covers, it sets the top bit of the pixel **already** in the framebuffer, leaves the other 15 bits alone and ignores colour calculation. VDP2 then reads that bit as the sprite-shadow or sprite-window flag. SaturnRecomp's renderers ignored the bit and drew the command like a normal one, so the shape was painted solid over the emerald.

**Fix.**
- **CPU rasteriser** (`runner/src/vdp1.c`): MSB on sets bit 15 of the existing dot (bit 7 in 8-bit framebuffer mode), still respecting clipping, mesh and transparent texels. The replace-mode fast path no longer skips these commands.
- **Vulkan compute shader** (`runner/shaders/vdp1.comp`): the same rule.

**Verification.**
- **New test:** `tests/vdp1_msb_on.c` has 14 checks covering palette and RGB destinations, colour calculation being ignored, transparent texels and mesh. The previous code fails 8 of them; the fixed code passes all 14.
- **Shader:** run through the project's GLSL-to-C++ shim on the same command lists, the fixed shader produces exactly the same framebuffer as the CPU rasteriser (0 differences).
- **Regressions:** all existing CPU, bus, sound and video tests still pass.

---

## Building from source

### Windows (MSYS2 MinGW-w64)

```powershell
# In an MSYS2 MINGW64 shell:
pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2 mingw-w64-x86_64-shaderc mingw-w64-x86_64-vulkan-headers mingw-w64-x86_64-vulkan-loader

# In PowerShell, from the repository root:
.\build.ps1          # runtime, tools and tests
.\tests\run_all.ps1  # test suite
```

`build.ps1` uses `-march=native`, which makes a fast build for your own machine but not one to share. For a build to distribute, use CMake with `-DSATURN_NATIVE=OFF`.

### CMake (Windows or Linux)

```sh
cmake -S . -B build -DSATURN_NATIVE=OFF
cmake --build build      # saturnwin (needs SDL2, Vulkan and glslc) and saturnboot (headless)
```

### Repository layout

| Path | What it is |
|---|---|
| `runner/` | Saturn hardware runtime: SH-2, VDP1/VDP2, SCSP, CD block, SDL2 window, Vulkan renderer |
| `runner/src/widescreen.c` | Sonic World 16:9 (projection patches, clip and erase widening) |
| `runner/src/cheats.c` | Mega Drive game detection and cheats |
| `games/sonicjam/` | Sonic Jam configuration (`game.toml`), notes and launch scripts. No game data |
| `recompiler/` | Disc, ISO9660, IP.BIN and configuration CLI |
| `tests/` | CPU, scheduler, video, sound and decoder tests |
| `tools/` | Diagnostics, the GLSL shim and release audit |
| `docs/` | Architecture, compatibility, testing and legal policy ([SaturnRecomp overview](docs/SATURNRECOMP.md)) |

Detailed Sonic Jam development notes are in [`games/sonicjam/NOTES.md`](games/sonicjam/NOTES.md).

---

## Known limits

- **Experimental runtime.** Compatibility, performance and audio accuracy are below mature emulators such as Ymir.
- **The HUD isn't moved to the screen edges** in widescreen. It stays centred.
- **Widescreen extras:** per-dot rotation coefficients in the margins and 8-bit framebuffer mode with internal scale above 1× aren't handled.
- **Not yet confirmed in play:** the cheats' emerald writes and Sonic 3 & Knuckles lock-on play, and the emerald fix on the real results screen (it's verified by tests, not on the game's own screen).

## Licence

This repository doesn't include a licence file yet. The bundled [Nuklear](external/nuklear/LICENSE) UI library is MIT or public domain.

## Legal

Sega Saturn, Sonic Jam and Sonic the Hedgehog are trademarks of SEGA. This project is not affiliated with or endorsed by SEGA. It contains no BIOS, game image, extracted game files, music or gameplay footage. See [Firmware, game data and release policy](docs/LEGAL.md). Don't open issues asking where to download copyrighted files.
