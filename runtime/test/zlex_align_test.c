/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 */
/* zlex_align_test.c -- the ZLEX reader gives the same answer for a blob at any byte offset.
 * A blob is often read in place from an embedded binary or a flash partition entry with no alignment
 * promise; a misaligned 16/32-bit load traps or reads the wrong bytes on the ESP32-S3. Built with
 * -fsanitize=undefined (alignment included), a wide load in vtts_zlex_init / vtts_zh_read_han fails here.
 * usage: zlex_align_test */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "vtts_text_zh.h"
#include "vtts_zlex.h"

static int failures;
#define CHECK(cond) do { \
        if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } \
    } while (0)

static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t *p, uint32_t v) { put16(p, v & 0xFFFF); put16(p + 2, v >> 16); }

static int s_calls, s_ids;

static void cb(void *user, const uint8_t *ids, int n)
{
    (void)user;
    s_calls++;
    s_ids = n;
    (void)ids;
}

int main(void)
{
    /* the smallest valid blob: 1 syllable (initial 0, final 0, tone 1), 1 character (U+4E00 -> syllable 0), no phrases */
    uint8_t blob[56];
    memset(blob, 0, sizeof blob);
    memcpy(blob, "ZLEX", 4);
    put16(blob + 4, 1);
    put16(blob + 6, 48);
    put32(blob + 8, 1);         /* syllables */
    put32(blob + 12, 1);        /* characters */
    put32(blob + 28, 48);       /* syllable table */
    put32(blob + 32, 52);       /* character table: keys, then syllable indexes */
    for (int k = 2; k < 5; k++) {
        put32(blob + 28 + 4 * k, 56);
    }
    blob[48] = 0;
    blob[49] = 0;
    blob[50] = 1;
    put16(blob + 52, 0);
    put16(blob + 54, 0);        /* the syllable index of the character */

    static uint8_t buf[64 + 4] __attribute__((aligned(4)));
    for (size_t off = 0; off < 4; off++) {
        memset(buf, 0, sizeof buf);
        memcpy(buf + off, blob, sizeof blob);
        vtts_zlex z;
        CHECK(vtts_zlex_init(&z, buf + off, sizeof blob) == 0);
        s_calls = 0;
        s_ids = 0;
        const int n = vtts_zh_read_han(&z, "\xE4\xB8\x80", cb, NULL);       // 一
        CHECK(n == 1 && s_calls == 1 && s_ids >= 1);
    }
    printf("%s zlex_align_test (%d failures)\n", failures ? "FAILED" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
