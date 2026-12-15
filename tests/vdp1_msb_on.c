/* vdp1_msb_on.c -- VDP1 "MSB on" draw mode (CMDPMOD bit 15).
 *
 * An MSB-on command does not draw its own colour. For every dot it covers, it
 * sets bit 15 of the word ALREADY in the framebuffer and leaves the other 15
 * bits alone; colour calculation is ignored (Ymir VDP1PlotPixel, Mednafen
 * PlotPixel<MSBOn>). VDP2 later reads that bit as the sprite shadow /
 * sprite-window flag.
 *
 * The renderer used to ignore bit 15 and draw the command like a normal one,
 * so the shape was painted solid over the sprite underneath: on Sonic Jam's
 * special-stage results screen the emerald came out as a black blot with a
 * blue rim.
 */
#include "saturn.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static saturn S;
static int fails;

static void ck(const char *what, uint32_t got, uint32_t want)
{
    if (got != want) {
        printf("  FAIL %-48s got %04X want %04X\n", what, got, want);
        fails++;
    }
}

static void v16(uint32_t a, uint16_t v)
{
    S.vdp1_vram[a & (VDP1_VRAM_SZ - 1)]       = (uint8_t)(v >> 8);
    S.vdp1_vram[(a + 1) & (VDP1_VRAM_SZ - 1)] = (uint8_t)v;
}

static uint16_t fbw(int x, int y)
{
    const uint8_t *fb = S.vdp1_fb[S.fb_draw];
    uint32_t o = (uint32_t)(y * 512 + x) * 2u;
    return (uint16_t)((fb[o] << 8) | fb[o + 1]);
}

/* One 16-word command at `at`; A = (xa,ya), C = (xc,yc), B/D from those. */
static void cmd(uint32_t at, uint16_t ctrl, uint16_t pmod, uint16_t colr,
                uint16_t srca, uint16_t size,
                int16_t xa, int16_t ya, int16_t xc, int16_t yc)
{
    v16(at + 0x00, ctrl);
    v16(at + 0x02, 0);
    v16(at + 0x04, pmod);
    v16(at + 0x06, colr);
    v16(at + 0x08, srca);
    v16(at + 0x0A, size);
    v16(at + 0x0C, (uint16_t)xa); v16(at + 0x0E, (uint16_t)ya);
    v16(at + 0x10, (uint16_t)xc); v16(at + 0x12, (uint16_t)ya);   /* B */
    v16(at + 0x14, (uint16_t)xc); v16(at + 0x16, (uint16_t)yc);   /* C */
    v16(at + 0x18, (uint16_t)xa); v16(at + 0x1A, (uint16_t)yc);   /* D */
    v16(at + 0x1C, 0);
    v16(at + 0x1E, 0);
}

static void run_list(void)
{
    memset(S.vdp1_fb[S.fb_draw], 0, VDP1_FB_SZ);
    memset(S.vdp1_meshfb[S.fb_draw], 0, VDP1_FB_SZ);
    vdp1_execute(&S);
}

int main(void)
{
    printf("VDP1 MSB-on draw mode\n");
    memset(&S, 0, sizeof S);
    sh2_reset(&S.master, &S, 0, 0x06004000u, 0x06100000u);
    S.cur = &S.master;

    /* 8x8 16-colour texture at 0x10000: row y holds index y+1. */
    for (int y = 0; y < 8; y++)
        for (int xb = 0; xb < 4; xb++) {
            uint8_t idx = (uint8_t)(y + 1);
            S.vdp1_vram[0x10000 + y * 4 + xb] = (uint8_t)((idx << 4) | idx);
        }

    /* ---- 1. palette sprite, then an MSB-on polygon over part of it ------- */
    /* Sprite at (10,20)-(17,27): framebuffer = 0x0100 + row + 1.
     * Polygon (cmd 4) at (10,20)-(13,23), pmod bit 15, colr 0x0000. */
    cmd(0x0000, 0x0000, 0x0000, 0x0100, 0x10000 / 8, (1 << 8) | 8, 10, 20, 0, 0);
    cmd(0x0020, 0x0004, 0x8000, 0x0000, 0, 0, 10, 20, 13, 23);
    cmd(0x0040, 0x0004, 0x8000, 0x1234, 0, 0, 40, 40, 41, 41);   /* over empty fb */
    v16(0x60, 0x8000);                                            /* END */
    run_list();
    ck("MSB set, sprite colour kept (row 0)", fbw(10, 20), 0x8101);
    ck("MSB set, sprite colour kept (row 3)", fbw(13, 23), 0x8104);
    ck("outside the polygon untouched",       fbw(15, 20), 0x0101);
    ck("below the polygon untouched",         fbw(10, 24), 0x0105);
    ck("MSB-on over empty dot: only MSB",     fbw(40, 40), 0x8000);
    ck("MSB-on never writes its colour",      fbw(41, 41) & 0x7FFFu, 0);

    /* ---- 2. colour calculation is ignored under MSB on ------------------- */
    /* RGB background polygon, then MSB on + half-transparency (pmod 0x8003). */
    cmd(0x0000, 0x0004, 0x0000, 0x8000 | (20 << 10) | (10 << 5) | 4, 0, 0, 60, 20, 63, 23);
    cmd(0x0020, 0x0004, 0x8003, 0x801F, 0, 0, 60, 20, 63, 23);
    cmd(0x0040, 0x0004, 0x8002, 0x801F, 0, 0, 64, 20, 64, 20);   /* half-luminance + MSB */
    v16(0x60, 0x8000);
    run_list();
    ck("MSB-on + half-transparency: no blend", fbw(61, 21), 0x8000 | (20 << 10) | (10 << 5) | 4);
    ck("MSB-on + half-luminance: only MSB",    fbw(64, 20), 0x8000);

    /* ---- 3. textured MSB-on sprite: transparent texels are skipped ------- */
    S.vdp1_vram[0x10000 + 0] = 0x01;   /* row 0, texel 0 = index 0 (transparent) */
    cmd(0x0000, 0x0004, 0x0000, 0x0222, 0, 0, 80, 20, 87, 27);            /* background */
    cmd(0x0020, 0x0000, 0x8000, 0x0100, 0x10000 / 8, (1 << 8) | 8, 80, 20, 0, 0);
    v16(0x40, 0x8000);
    run_list();
    ck("transparent texel: dot untouched",     fbw(80, 20), 0x0222);
    ck("opaque texel: background + MSB",       fbw(81, 20), 0x8222);
    S.vdp1_vram[0x10000 + 0] = 0x11;

    /* ---- 4. mesh still applies (checkerboard) ---------------------------- */
    cmd(0x0000, 0x0004, 0x0000, 0x0333, 0, 0, 100, 20, 103, 23);
    cmd(0x0020, 0x0004, 0x8100, 0x0000, 0, 0, 100, 20, 103, 23);
    v16(0x40, 0x8000);
    run_list();
    ck("mesh MSB-on: even dot gets MSB",       fbw(100, 20), 0x8333);
    ck("mesh MSB-on: odd dot untouched",       fbw(101, 20), 0x0333);

    if (fails) { printf("FAIL: %d MSB-on check(s)\n", fails); return 1; }
    printf("PASS: VDP1 MSB-on (%d checks)\n", 14);
    return 0;
}
