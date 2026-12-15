/* Sonic World-only 16:9 (optional, easy to remove: delete this file, the
 * g_ws_* references in vdp1.c / vdp2.c / bus.c / window.c / boot.c, and the
 * CMake entry).
 *
 * Active only while the Sonic World 3D engine is running -- recognised by its
 * per-frame DMA of the HWRAM command list 0x060E7000 -> VDP1 VRAM. Menus,
 * the museum sections and everything else keep the stock 4:3 path.
 * The engine hard-codes a 320x224 viewport (half-width 160, half-height 112)
 * in its vertex projection/outcode routines; the six `mov #80,r12 ; shll r12`
 * sites are widened to `mov #100,r12 ; shll r12` (400 px, 16:9 at 224 lines).
 *
 * The billboard/ring path has its own centre: `mov.w @(pool),r0 ; add r0,r4`
 * at 0x06046358 loads the half-width from a 16-bit constant at 0x060463A4.
 * It was left at 160, which put every ring 40 pixels left of its shadow. */
#include "saturn.h"
#include <stdio.h>
#include <stdlib.h>

int g_ws_active;
static uint64_t ws_seen;
static int ws_off_env = -1;

#define WS_COUNT 6
static const uint32_t ws_sites[WS_COUNT] = {
    0x06044CCA, 0x0604534E, 0x060459F6, 0x06045B64, 0x06045D4A, 0x06045ECA };

/* Billboard centre: the instruction pair that reads the constant must be
 * the expected one before the constant is touched. */
static uint8_t *ws_ptr(saturn *s, uint32_t a);
#define WS_CENTRE_CODE 0x06046358u
#define WS_CENTRE_POOL 0x060463A4u
static int ws_centre(saturn *s, int wide)
{
    uint8_t *c = ws_ptr(s, WS_CENTRE_CODE), *p = ws_ptr(s, WS_CENTRE_POOL);
    if (!(c[0] == 0x90 && c[1] == 0x24 && c[2] == 0x34 && c[3] == 0x0C)) return 0;
    if (p[0] != 0x00 || (p[1] != 0xA0 && p[1] != 0xC8)) return 0;
    if (wide && p[1] == 0xA0) {
        static int told;
        if (!told) { told = 1; fprintf(stderr, "[widescreen] billboard centre patched\n"); }
    }
    p[1] = wide ? 0xC8 : 0xA0;
    return 1;
}

void ws_note_list_dma(saturn *s) { ws_seen = s->frames + 1; }

static uint8_t *ws_ptr(saturn *s, uint32_t a) { return &s->wram_h[a & (WRAM_H_SIZE - 1)]; }

void ws_poll(saturn *s)
{
    int i;
    if (ws_off_env < 0) ws_off_env = getenv("SATURN_NOWIDE") != NULL;
    if (ws_off_env) { g_ws_active = 0; return; }
    if (!ws_seen || s->frames > ws_seen + 3) {
        /* Left the 3D engine: restore the original code if we patched it. */
        for (i = 0; i < WS_COUNT; i++) {
            uint8_t *p = ws_ptr(s, ws_sites[i]);
            if (p[0] == 0xEC && p[1] == 0x64 && p[2] == 0x4C && p[3] == 0x00) p[1] = 0x50;
        }
        ws_centre(s, 0);
        g_ws_active = 0;
        return;
    }
    ws_centre(s, 1);
    for (i = 0; i < WS_COUNT; i++) {
        uint8_t *p = ws_ptr(s, ws_sites[i]);
        if (p[0] == 0xEC && p[1] == 0x50 && p[2] == 0x4C && p[3] == 0x00) p[1] = 0x64;
        else if (!(p[0] == 0xEC && p[1] == 0x64)) { g_ws_active = 0; return; } /* not our code */
    }
    /* Museum screens (History, Music, Movies...) run the VDP2 in 640/704-wide
     * hi-res modes while the Sonic World engine is still resident. Widescreen
     * is a 320-wide-mode feature only: in hi-res it cropped them to their
     * centre half. */
    g_ws_active = (s->vdp2_reg[0] & 3u) == 0;
}
