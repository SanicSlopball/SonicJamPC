#ifndef SATURN_CHEATS_H
#define SATURN_CHEATS_H
#include "saturn.h"
/* Cheats for the Genesis games inside Sonic Jam. Harmless in every other game. */
void cheats_set(int rings, int lives, int emeralds);
void cheats_poll(saturn *s);
const char *cheats_status(void);   /* "Sonic 1", ... or "no Genesis game running" */
#endif
