#!/bin/bash
# Launch Sonic Jam with the CPU compositor (MSYS2/Linux). Run from the repo root.
SATURN_RENDERER=software ./runner/saturnwin.exe ./games/sonicjam/game.toml "$@"
