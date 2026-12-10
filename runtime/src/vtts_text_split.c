/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 */
/* vtts_text_split.c -- sentence splitter for long text; see vtts_text_split.h. */
#include "vtts_text_split.h"

#include <stdint.h>

#include "vtts_text_dot.h"

static int is_space(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v';
}

/* Bytes of a sentence terminator that needs white space after it, at s: . ! ? U+2026 (ellipsis) and */
/* the Arabic U+061F ؟ U+061B ؛ U+06D4 ۔; 0 if none */
static size_t term_len(const unsigned char *s)
{
    if (s[0] == '.' || s[0] == '!' || s[0] == '?') {
        return 1;
    }
    if (s[0] == 0xE2 && s[1] == 0x80 && s[2] == 0xA6) {
        return 3;
    }
    if ((s[0] == 0xD8 && (s[1] == 0x9F || s[1] == 0x9B)) || (s[0] == 0xDB && s[1] == 0x94)) {
        return 2;
    }
    return 0;
}

/* Bytes of a sentence terminator that ends the chunk by itself, at s (no space after it in Chinese, */
/* Hindi, Khmer or Burmese text): U+3002 。 U+FF01 ！ U+FF1F ？ U+FF1B ；, the Devanagari U+0964 । */
/* U+0965 ॥, the Khmer U+17D4 ។ U+17D5 ៕ and the Burmese U+104B ။; 0 if none */
static size_t cjk_term_len(const unsigned char *s)
{
    if (s[0] == 0xE3 && s[1] == 0x80 && s[2] == 0x82) {
        return 3;
    }
    if (s[0] == 0xEF && s[1] == 0xBC && (s[2] == 0x81 || s[2] == 0x9F || s[2] == 0x9B)) {
        return 3;
    }
    if (s[0] == 0xE0 && s[1] == 0xA5 && (s[2] == 0xA4 || s[2] == 0xA5)) {
        return 3;
    }
    if (s[0] == 0xE1 && ((s[1] == 0x9F && (s[2] == 0x94 || s[2] == 0x95)) || (s[1] == 0x81 && s[2] == 0x8B))) {
        return 3;
    }
    return 0;
}

/* One code point of UTF-8 at s into *c; returns its bytes (an invalid byte is one U+FFFD). Never */
/* reads past a NUL: a NUL is not a continuation byte. */
static size_t dec1(const unsigned char *s, uint32_t *c)
{
    const unsigned char b = s[0];
    size_t n = b < 0x80 ? 1 : b >= 0xC2 && b < 0xE0 ? 2 : b >= 0xE0 && b < 0xF0 ? 3 : b >= 0xF0 && b < 0xF5 ? 4 : 0;
    if (n == 1) {
        *c = b;
        return 1;
    }
    uint32_t v = n ? (uint32_t)(b & (0x7F >> n)) : 0;
    for (size_t k = 1; k < n; k++) {
        if ((s[k] & 0xC0) != 0x80) {
            n = 0;
            break;
        }
        v = v << 6 | (uint32_t)(s[k] & 0x3F);
    }
    *c = n ? v : 0xFFFD;
    return n ? n : 1;
}

#define DOT_BACK 96     /* bytes before the dot the front-end's rule sees */
#define DOT_AHEAD 48    /* code points after the dot it sees */

/* The dot at s[dot] (start <= dot, the chunk starts at start) is followed by white space: 1 when */
/* the front-end keeps it inside the sentence in mode lang (vtts_text_dot_continues) */
static int dot_continues(const unsigned char *s, size_t start, size_t dot, int lang)
{
    uint32_t cp[DOT_BACK + 1 + DOT_AHEAD];
    size_t p = dot - start > DOT_BACK ? dot - DOT_BACK : start;
    while (p < dot && (s[p] & 0xC0) == 0x80) {
        p++;                                /* start the window on a character */
    }
    int n = 0;
    while (p <= dot) {                      /* at most DOT_BACK + 1 code points, the dot last */
        p += dec1(s + p, &cp[n++]);
    }
    const int i = n;                        /* the white space after the dot */
    while (s[p] && n < DOT_BACK + 1 + DOT_AHEAD) {
        p += dec1(s + p, &cp[n++]);
    }
    return vtts_text_dot_continues(lang, cp, n, i);
}

/* Bytes of a full-width comma at s (U+FF0C ， U+3001 、): a preferred cut of a chunk over the limit; 0 if none */
static size_t cjk_comma_len(const unsigned char *s)
{
    if ((s[0] == 0xEF && s[1] == 0xBC && s[2] == 0x8C) || (s[0] == 0xE3 && s[1] == 0x80 && s[2] == 0x81)) {
        return 3;
    }
    return 0;
}

/* Bytes of a closing quote or bracket at s: " ' ) ] } U+201D U+2019 U+00BB, and the CJK ones U+300D 」 U+300F 』 */
/* U+FF09 ）; 0 if none */
static size_t close_len(const unsigned char *s)
{
    if (s[0] == 0xE3 && s[1] == 0x80 && (s[2] == 0x8D || s[2] == 0x8F)) {
        return 3;
    }
    if (s[0] == 0xEF && s[1] == 0xBC && s[2] == 0x89) {
        return 3;
    }
    if (s[0] == '"' || s[0] == '\'' || s[0] == ')' || s[0] == ']' || s[0] == '}') {
        return 1;
    }
    if (s[0] == 0xE2 && s[1] == 0x80 && (s[2] == 0x9D || s[2] == 0x99)) {
        return 3;
    }
    if (s[0] == 0xC2 && s[1] == 0xBB) {
        return 2;
    }
    return 0;
}

size_t vtts_text_split_next(const char *text, size_t max_bytes, int lang, size_t *len)
{
    *len = 0;
    if (!text) {
        return 0;
    }
    const unsigned char *s = (const unsigned char *)text;
    if (max_bytes < 4) {
        max_bytes = 4;      /* room for one UTF-8 sequence: always make progress */
    }
    size_t start = 0;
    while (is_space(s[start])) {
        start++;
    }
    if (!s[start]) {
        return start;
    }
    size_t p = start, end = 0, cut = 0;     /* cut: preferred end when the limit is hit */
    while (s[p]) {
        if (p - start >= max_bytes) {
            break;
        }
        const unsigned char c = s[p];
        if (c == '\n' || c == '\r') {
            end = p;
            break;
        }
        const size_t cj = cjk_term_len(s + p);
        if (cj) {
            size_t q = p + cj, k;
            while ((k = term_len(s + q)) != 0 || (k = cjk_term_len(s + q)) != 0 || (k = close_len(s + q)) != 0) {
                q += k;
            }
            if (q - start <= max_bytes) {
                end = q;
                break;
            }
            if (p + cj - start <= max_bytes) {
                cut = p + cj;               /* the closers would overrun the limit: cut right after the terminator */
            }
            p += cj;
            continue;
        }
        const size_t t = term_len(s + p);
        if (t) {
            size_t q = p + t, k;
            while ((k = term_len(s + q)) != 0 || (k = close_len(s + q)) != 0) {
                q += k;
            }
            /* an end before white space, unless the front-end keeps the dot inside the sentence */
            if ((!s[q] || is_space(s[q])) && !(s[q] && s[q - 1] == '.' && dot_continues(s, start, q - 1, lang))) {
                if (q - start <= max_bytes) {
                    end = q;
                    break;
                }
                if (p + t - start <= max_bytes) {
                    cut = p + t;            /* the closers would overrun the limit: cut right after the terminator */
                }
            }
            p += t;
            continue;
        }
        if (is_space(c)) {
            cut = p;
        } else if (c == ',' || c == ';' || c == ':') {
            cut = p + 1;
        } else if (cjk_comma_len(s + p)) {
            if (p + 3 - start <= max_bytes) {
                cut = p + 3;                /* a comma that straddles the limit would overrun it */
            }
            p += 2;                         /* the rest of the 3 byte comma */
        }
        p++;
    }
    if (!end) {
        if (!s[p] && p - start <= max_bytes) {
            end = p;                        /* the text ends inside this chunk */
            /* (a terminator that straddles the limit can carry p past it) */
        } else if (cut > start) {
            end = cut;
        } else {
            end = start + max_bytes;        /* one long word: cut on a UTF-8 boundary */
            while (end > start + 1 && (s[end] & 0xC0) == 0x80) {
                end--;
            }
        }
    }
    while (end > start && is_space(s[end - 1])) {
        end--;
    }
    *len = end - start;
    return start;
}
