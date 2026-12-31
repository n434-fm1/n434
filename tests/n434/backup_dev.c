/* Fake FM-1 for the test of n434-backup.html: kit_backup.h against a fake flash, over stdin/stdout.
 * Line in: hex of the bytes between F0 and F7 | "HASH" | "SCRAMBLE" | "BOOTS" | "PEEK at n" (hex). Line out: hex of the answer (F0..F7) or "-". */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define DINGHY_HOST 1
#define KIT_BACKUP_TEST 1
#define BOARD_SMK37 0
#define APP_NAME "N434"
#define APP_VER "1.8.0"
#include "store.h"
static uint8_t FL[0x100000];
static uint8_t flash_ok = 1;
static volatile uint32_t fm1_ms;
static int stops, boots;
#define BACKUP_TAG0 'N'
#define BACKUP_TAG1 '4'
#define BACKUP_STOP() (stops++)
static int st_read(uint32_t off, void *d, uint32_t n) { memcpy(d, FL + off, n); return 0; }
static int fl_erase4k(uint32_t off, uint32_t *t) { (void)t; memset(FL + off, 0xFF, 0x1000); return 0; }
static int fl_write(uint32_t off, const uint8_t *s, uint32_t n) { uint32_t i; for (i = 0; i < n; i++) FL[off + i] &= s[i]; return 0; }
static void fm1_wdt_feed(void) {}
static int ota_frame_get(const uint8_t **p, uint32_t *n) { (void)p; (void)n; return 0; }
static void ota_frame_done(void) {}
#define C_BLACK 0
#define C_WHITE 0xFFFF
#define RGB(r, g, b) 0
static int FONT_L, FONT_S;
static void lcd_fill(int x, int y, int w, int h, int c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
static void draw_text_box(int x, int y, int w, const int *f, const char *s, int c, int a) { (void)x; (void)y; (void)w; (void)f; (void)s; (void)c; (void)a; }
#include "kit_backup.h"
static uint32_t hash_regions(void)
{
    uint32_t h = 2166136261u, i, j;
    for (i = 0; i < BK_NREG; i++)
        for (j = 0; j < BK_REG[i].sectors * 0x1000u; j++) h = (h ^ FL[BK_REG[i].at + j]) * 16777619u;
    return h;
}
static void fill(uint32_t seed)
{
    uint32_t i, j;
    for (i = 0; i < BK_NREG; i++)
        for (j = 0; j < BK_REG[i].sectors * 0x1000u; j++) {
            seed = seed * 1103515245u + 12345u;
            FL[BK_REG[i].at + j] = (j & 0x1000u) && (j & 0x2000u) ? 0xFF : (uint8_t)(seed >> 16);   /* (empty pieces too) */
        }
}
int main(void)
{
    static char line[4096];
    static uint8_t q[2048];
    fill(1);
    while (fgets(line, sizeof line, stdin)) {
        uint32_t n = 0, w, i; int rb = 0;
        if (!strncmp(line, "HASH", 4)) { printf("%08x\n", hash_regions()); fflush(stdout); continue; }
        if (!strncmp(line, "SCRAMBLE", 8)) { fill(99); printf("ok\n"); fflush(stdout); continue; }
        if (!strncmp(line, "PEEK", 4)) { unsigned a = 0, k = 0; sscanf(line + 4, "%x %x", &a, &k); for (i = 0; i < k; i++) printf("%02x", FL[(a + i) & 0xFFFFFu]); printf("\n"); fflush(stdout); continue; }
        if (!strncmp(line, "BOOTS", 5)) { printf("%d %d\n", boots, stops); fflush(stdout); continue; }
        for (i = 0; line[i] && line[i + 1] && line[i] != '\n'; i += 2) { unsigned v; sscanf(line + i, "%2x", &v); q[n++] = (uint8_t)v; }
        w = bk_handle(q, n, &rb);
        if (rb) { boots++; bk_lock = 0; }
        if (!w) { printf("-\n"); fflush(stdout); continue; }
        for (i = 0; i < w; i++) printf("%02x", bk_out[i]);
        printf("\n"); fflush(stdout);
    }
    return 0;
}
