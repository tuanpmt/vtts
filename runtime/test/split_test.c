/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 */
/* split_test.c -- vtts_text_split_next: sentences, per-mode dot rules, limits, UTF-8 and CJK cuts.
 * usage: split_test */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vtts_text.h" /* VTTS_LANG_* */
#include "vtts_text_split.h"

static int failures;
#define CHECK(cond) do { \
        if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } \
    } while (0)

#define MAXC 32

/* Splits text read in mode lang into at most MAXC chunks, copied NUL terminated into out[]; returns */
/* the count */
static int split_lang(const char *text, size_t max, int lang, char out[][512])
{
    int n = 0;
    const char *p = text;
    for (;;) {
        size_t len = 0;
        const size_t off = vtts_text_split_next(p, max, lang, &len);
        if (len == 0) {
            break;
        }
        if (n < MAXC) {
            memcpy(out[n], p + off, len < 511 ? len : 511);
            out[n][len < 511 ? len : 511] = 0;
        }
        n++;
        p += off + len;
    }
    return n;
}

static int split_all(const char *text, size_t max, char out[][512])
{
    return split_lang(text, max, VTTS_LANG_VI, out);
}

static void test_split_sentences_vi_en(void)
{
    static char c[MAXC][512];
    int n = split_all("Xin chào. Hello world!  Mở Wi-Fi rồi chọn network của bạn? 8h30 sáng mai.", 300, c);
    CHECK(n == 4);
    CHECK(strcmp(c[0], "Xin chào.") == 0);
    CHECK(strcmp(c[1], "Hello world!") == 0);
    CHECK(strcmp(c[2], "Mở Wi-Fi rồi chọn network của bạn?") == 0);
    CHECK(strcmp(c[3], "8h30 sáng mai.") == 0);

    /* decimals, times, dates, versions and dotted abbreviations stay whole */
    n = split_all("Giá 3.5 triệu lúc 8.30, ngày 14/11/2026, bản v0.11 ở TP.HCM.", 300, c);
    CHECK(n == 1 && strcmp(c[0], "Giá 3.5 triệu lúc 8.30, ngày 14/11/2026, bản v0.11 ở TP.HCM.") == 0);

    /* runs of terminators, closing quotes and brackets stay with their sentence */
    n = split_all("Thật sao?! \"Đúng vậy.\" (Hết.) Wait\xE2\x80\xA6 next", 300, c);
    CHECK(n == 5);
    CHECK(strcmp(c[0], "Thật sao?!") == 0);
    CHECK(strcmp(c[1], "\"Đúng vậy.\"") == 0);
    CHECK(strcmp(c[2], "(Hết.)") == 0);
    CHECK(strcmp(c[3], "Wait\xE2\x80\xA6") == 0 && strcmp(c[4], "next") == 0);
    n = split_all("Wait\xE2\x80\xA6 next one", 300, c);
    CHECK(n == 2 && strcmp(c[0], "Wait\xE2\x80\xA6") == 0 && strcmp(c[1], "next one") == 0);

    /* a line break always ends a chunk; blank lines and surrounding spaces vanish */
    n = split_all("  Dòng một\n\n  Line two \r\nba", 300, c);
    CHECK(n == 3 && strcmp(c[0], "Dòng một") == 0 && strcmp(c[1], "Line two") == 0 && strcmp(c[2], "ba") == 0);

    /* nothing to read */
    CHECK(split_all("", 300, c) == 0);
    CHECK(split_all(" \n\t \r\n", 300, c) == 0);
    n = split_all("...", 300, c);
    CHECK(n == 1 && strcmp(c[0], "...") == 0);      // punctuation only: the front-end yields no ids
    size_t len = 7;
    CHECK(vtts_text_split_next(NULL, 300, VTTS_LANG_VI, &len) == 0 && len == 0);
}

static void test_split_long_without_punctuation(void)
{
    static char c[MAXC][512];
    /* 2000 bytes of words without punctuation: cut at a space, every chunk within the limit */
    static char text[2100];
    text[0] = 0;
    while (strlen(text) < 2000) {
        strcat(text, "word ");
    }
    size_t total = 0, chunks = 0, len = 0;
    const char *p = text;
    for (;;) {
        const size_t off = vtts_text_split_next(p, 200, VTTS_LANG_VI, &len);
        if (len == 0) {
            break;
        }
        CHECK(len <= 200);
        CHECK(p[off] == 'w' && p[off + len - 1] == 'd');     /* whole words */
        total += len;
        chunks++;
        p += off + len;
    }
    CHECK(chunks >= 10 && chunks <= 11);
    CHECK(total + chunks == 2000);      /* every word kept, one space dropped per chunk */

    /* a commas-only run prefers to cut after a comma or a space */
    int n = split_all("một, hai, ba, bốn, năm, sáu, bảy, tám, chín, mười", 20, c);
    CHECK(n >= 3);
    for (int i = 0; i < n && i < MAXC; i++) {
        CHECK(strlen(c[i]) <= 20 && c[i][0] != ' ');
    }

    /* one long "word" of 2-byte letters: hard cut, never inside a UTF-8 sequence */
    static char word[1100];
    word[0] = 0;
    for (int i = 0; i < 500; i++) {
        strcat(word, "\xC6\xB0");       // ư
    }
    p = word;
    total = 0;
    for (;;) {
        const size_t off = vtts_text_split_next(p, 101, VTTS_LANG_VI, &len);
        if (len == 0) {
            break;
        }
        CHECK(len <= 101 && len % 2 == 0);
        CHECK(((unsigned char)p[off] & 0xC0) != 0x80);
        total += len;
        p += off + len;
    }
    CHECK(total == 1000);

    /* a tiny limit still makes progress */
    n = split_all("abc def", 1, c);
    CHECK(n >= 2);
}

/* an ellipsis that starts 1-2 bytes before the limit at the very end of the text, */
/* with no earlier terminator, must not give a chunk longer than max_bytes */
static void test_split_ellipsis_at_limit(void)
{
    for (size_t lead = 395; lead <= 399; lead++) {
        static char text[512];
        memset(text, 'a', lead);
        memcpy(text + lead, "\xE2\x80\xA6", 4);      // U+2026 then NUL
        const char *p = text;
        size_t total = 0, len = 0;
        for (int guard = 0; guard < 8; guard++) {
            const size_t off = vtts_text_split_next(p, 399, VTTS_LANG_VI, &len);
            if (len == 0) {
                break;
            }
            CHECK(len <= 399);
            CHECK(((unsigned char)p[off] & 0xC0) != 0x80);
            CHECK(((unsigned char)p[off + len] & 0xC0) != 0x80);
            /* copy like tts_frontend_run does into a 400-byte piece (ASan catches overflow) */
            char *piece = malloc(400);
            memcpy(piece, p + off, len);
            piece[len] = 0;
            free(piece);
            total += len;
            p += off + len;
        }
        CHECK(total == lead + 3);       /* every byte kept, no spaces to drop */
    }
}

/* 。！？； end a chunk with no space after them; closing quotes stay with it; ， is only a cut */
static void test_split_chinese(void)
{
    char out[MAXC][512];
    int n = split_all("你好，我是小兰。今天天气好！你呢？好；再见", 400, out);
    CHECK(n == 5);
    CHECK(!strcmp(out[0], "你好，我是小兰。") && !strcmp(out[1], "今天天气好！") && !strcmp(out[2], "你呢？"));
    CHECK(!strcmp(out[3], "好；") && !strcmp(out[4], "再见"));
    n = split_all("他说：「你好。」然后走了。", 400, out);
    CHECK(n == 2 && !strcmp(out[0], "他说：「你好。」") && !strcmp(out[1], "然后走了。"));
    n = split_all("真的吗？！下一句。", 400, out);
    CHECK(n == 2 && !strcmp(out[0], "真的吗？！"));
    /* too long for one chunk and no terminator: cut after the last ， within the limit, on a character boundary */
    n = split_all("一二三四五，六七八九十十", 21, out);
    CHECK(n == 2 && !strcmp(out[0], "一二三四五，") && !strcmp(out[1], "六七八九十十"));
    n = split_all("一二三四五六七八九十十一十二", 10, out);      // no comma: cut at a UTF-8 boundary (9 bytes)
    CHECK(n >= 2 && strlen(out[0]) % 3 == 0);
    n = split_all("A. B。C", 400, out);                         // Latin and Chinese mixed
    CHECK(n == 3 && !strcmp(out[0], "A.") && !strcmp(out[1], "B。") && !strcmp(out[2], "C"));
}

/* no chunk may exceed max_bytes, whatever full-width mark straddles the limit */
static void test_split_cjk_limit(void)
{
    static const char *const marks[] = {"，", "、", "。", "！", "？", "；"};
    char out[MAXC][512];
    /* repro: the comma ends at byte 21, max is 20; cut must fall back to a character boundary */
    int n = split_all("一二三四五六，七八", 20, out);
    CHECK(n == 2 && !strcmp(out[0], "一二三四五六") && !strcmp(out[1], "，七八"));
    /* the closing quote after 。 would pass the limit: cut right after 。, not in the middle of a word */
    n = split_all("一二三。”四五六七八九", 12, out);
    CHECK(n >= 2 && !strcmp(out[0], "一二三。") && out[1][0] == '\xE2');
    for (size_t m = 0; m < sizeof marks / sizeof marks[0]; m++) {
        for (size_t pad = 0; pad < 7; pad++) {
            char text[128] = "";
            for (size_t i = 0; i < pad; i++) {
                strcat(text, "一");
            }
            strcat(text, marks[m]);
            strcat(text, "二三四五六七八九十甲乙丙丁戊");
            strcat(text, marks[m]);
            strcat(text, "尾");
            for (size_t max = 4; max <= 40; max++) {
                n = split_all(text, max, out);
                size_t total = 0;
                for (int i = 0; i < n && i < MAXC; i++) {
                    CHECK(strlen(out[i]) <= max);
                    CHECK(strlen(out[i]) % 3 == 0);     /* only full-width characters here: no split character */
                    total += strlen(out[i]);
                }
                CHECK(n < MAXC && total == strlen(text));
            }
        }
    }
}

/* text split in mode lang (limit 300) gives exactly the chunks of want (NULL terminated); prints the */
/* chunks it got when not */
#define EXPECT(lang, text, ...) expect_chunks(__LINE__, lang, text, (const char *const[]){__VA_ARGS__, NULL})
static void expect_chunks(int line, int lang, const char *text, const char *const *want)
{
    static char c[MAXC][512];
    const int n = split_lang(text, 300, lang, c);
    int ok = 1, k = 0;
    for (; want[k]; k++) {
        ok &= k < n && strcmp(c[k], want[k]) == 0;
    }
    ok &= n == k;
    if (!ok) {
        printf("FAIL %s:%d: \"%s\" (mode %d) gave %d chunks:", __FILE__, line, text, lang, n);
        for (int i = 0; i < n && i < MAXC; i++) {
            printf(" [%s]", c[i]);
        }
        printf("\n");
        failures++;
    }
}

/* a dot before white space ends a chunk only where vtts_text_to_ids_ex ends the sentence in the mode */
static void test_split_dot_rules(void)
{
    /* every mode: a dot after a Thai or Khmer letter is an abbreviation */
    EXPECT(VTTS_LANG_TH, "ปี พ.ศ. 2567 ok. Next one.", "ปี พ.ศ. 2567 ok.", "Next one.");
    EXPECT(VTTS_LANG_VI, "ปี พ.ศ. 2567 ok. Next one.", "ปี พ.ศ. 2567 ok.", "Next one.");
    EXPECT(VTTS_LANG_KM, "ឆ្នាំ ព.ស. 2567 ok. Next one.", "ឆ្នាំ ព.ស. 2567 ok.", "Next one.");
    /* every mode: a dot before a lower-case Cyrillic word; an upper-case one still ends the sentence */
    EXPECT(VTTS_LANG_RU, "Это, т. е. пример. Улица ул. Ленина.", "Это, т. е. пример.", "Улица ул.", "Ленина.");
    EXPECT(VTTS_LANG_EN, "Это, т. е. пример. Next.", "Это, т. е. пример.", "Next.");
    /* tr: a digit, a dot, one space and a lower-case word is an ordinal; two spaces or another mode split */
    EXPECT(VTTS_LANG_TR, "Ali 5. sınıfta. Okul güzel.", "Ali 5. sınıfta.", "Okul güzel.");
    EXPECT(VTTS_LANG_TR, "Ali 5.  sınıfta.", "Ali 5.", "sınıfta.");
    EXPECT(VTTS_LANG_VI, "Ali 5. sınıfta.", "Ali 5.", "sınıfta.");
    /* fi, el, da: a dot before a lower-case letter of the language or a digit */
    EXPECT(VTTS_LANG_FI, "Katso n. 50 sivua. Se on 3. toukokuuta. Hyvä.", "Katso n. 50 sivua.",
           "Se on 3. toukokuuta.", "Hyvä.");
    EXPECT(VTTS_LANG_VI, "Katso n. 50 sivua.", "Katso n.", "50 sivua.");
    EXPECT(VTTS_LANG_EL, "Περίπου 5 χλμ. σε απόσταση. Ναι.", "Περίπου 5 χλμ. σε απόσταση.", "Ναι.");
    EXPECT(VTTS_LANG_DA, "Det sker den 5. marts. Godt.", "Det sker den 5. marts.", "Godt.");
    /* de: ordinals and abbreviations keep their dot (split_sentences_de) */
    EXPECT(VTTS_LANG_DE, "Wir treffen uns am 3. Mai. Das ist z. B. gut. Ende.", "Wir treffen uns am 3. Mai.",
           "Das ist z. B. gut.", "Ende.");
    EXPECT(VTTS_LANG_VI, "Wir treffen uns am 3. Mai.", "Wir treffen uns am 3.", "Mai.");
    /* nl, sv, no: abbreviations, initials and the Norwegian ordinal (scan_norm.split_sentences) */
    EXPECT(VTTS_LANG_NL, "Dat is bijv. een test. J. Smit kwam. Ja.", "Dat is bijv. een test.", "J. Smit kwam.", "Ja.");
    EXPECT(VTTS_LANG_SV, "A. Svensson kom hem. Ja.", "A. Svensson kom hem.", "Ja.");
    EXPECT(VTTS_LANG_NO, "Den 17. mai er fin. Ja.", "Den 17. mai er fin.", "Ja.");
    EXPECT(VTTS_LANG_VI, "Den 17. mai er fin.", "Den 17.", "mai er fin.");
    /* lo: a dot after a Lao letter */
    EXPECT(VTTS_LANG_LO, "ປີ ຄ.ສ. 2024 ok. Next.", "ປີ ຄ.ສ. 2024 ok.", "Next.");
    EXPECT(VTTS_LANG_VI, "ປີ ຄ.ສ. 2024 ok.", "ປີ ຄ.ສ.", "2024 ok.");
    /* a dot that continues is not a cut of a chunk over the limit either: the cut goes to a space */
    static char c[MAXC][512];
    int n = split_lang("Am 3. Mai war es kalt", 12, VTTS_LANG_DE, c);
    CHECK(n == 2 && strcmp(c[0], "Am 3. Mai") == 0 && strcmp(c[1], "war es kalt") == 0);
    /* a long sentence before the dot: the rule still sees the word in front of it */
    static char text[1200];
    text[0] = 0;
    while (strlen(text) < 1000) {
        strcat(text, "lang ");
    }
    strcat(text, "am 3. Mai. Ende.");
    n = split_lang(text, 2000, VTTS_LANG_DE, c);
    CHECK(n == 2 && strcmp(c[1], "Ende.") == 0);
}

/* the Devanagari, Khmer and Burmese terminators end a chunk with no space; the Arabic ones need one */
static void test_split_other_scripts(void)
{
    EXPECT(VTTS_LANG_HI, "नमस्ते। आप कैसे हैं॥अच्छा", "नमस्ते।", "आप कैसे हैं॥", "अच्छा");
    EXPECT(VTTS_LANG_KM, "សួស្តី។ខ្ញុំសុខសប្បាយ៕ចប់", "សួស្តី។", "ខ្ញុំសុខសប្បាយ៕", "ចប់");
    EXPECT(VTTS_LANG_MY, "မင်္ဂလာပါ။နေကောင်းလား။", "မင်္ဂလာပါ။", "နေကောင်းလား။");
    EXPECT(VTTS_LANG_AR, "مرحبا؟ كيف حالك؛ أنا بخير۔ نعم", "مرحبا؟", "كيف حالك؛", "أنا بخير۔", "نعم");
    EXPECT(VTTS_LANG_AR, "مرحبا؟كيف حالك", "مرحبا؟كيف حالك");      /* no space after it: one sentence */
    EXPECT(VTTS_LANG_HI, "उसने कहा \"ठीक है।\" फिर", "उसने कहा \"ठीक है।\"", "फिर");
    /* over the limit with no other cut: right after the terminator, never inside it */
    static const char *const marks[] = {"।", "॥", "។", "៕", "။"};
    char out[MAXC][512];
    for (size_t m = 0; m < sizeof marks / sizeof marks[0]; m++) {
        for (size_t max = 4; max <= 24; max++) {
            char text[128] = "abcdefg";
            strcat(text, marks[m]);
            strcat(text, "hijklmnopqrstu");
            strcat(text, marks[m]);
            const int n = split_all(text, max, out);
            size_t total = 0;
            for (int i = 0; i < n && i < MAXC; i++) {
                CHECK(strlen(out[i]) <= max);
                CHECK(((unsigned char)out[i][0] & 0xC0) != 0x80);
                total += strlen(out[i]);
            }
            CHECK(n < MAXC && total == strlen(text));
            if (max >= 10) {
                CHECK(strcmp(out[0], "abcdefg") != 0 && strncmp(out[0], "abcdefg", 7) == 0 && strlen(out[0]) == 10);
            }
        }
    }
}

/* the closing quotes after . ! ? would pass the limit: cut right after the terminator, as after 。 */
static void test_split_latin_closer_at_limit(void)
{
    char out[MAXC][512];
    int n = split_all("Hi there.\"\"\" More.", 10, out);
    CHECK(n >= 2 && strcmp(out[0], "Hi there.") == 0 && out[1][0] == '"');
    n = split_all("Is it?!)) Yes.", 7, out);
    CHECK(n >= 2 && strcmp(out[0], "Is it?!") == 0);
    n = split_all("Is it?!)) Yes.", 6, out);
    CHECK(n >= 2 && strcmp(out[0], "Is it?") == 0);
    /* no white space after the closers: not an end, so the cut stays at the last space */
    n = split_all("Hi there.\"x more", 10, out);
    CHECK(n >= 2 && strcmp(out[0], "Hi") == 0);
}

int main(void)
{
    test_split_cjk_limit();
    test_split_chinese();
    test_split_sentences_vi_en();
    test_split_long_without_punctuation();
    test_split_ellipsis_at_limit();
    test_split_dot_rules();
    test_split_other_scripts();
    test_split_latin_closer_at_limit();
    printf("%s split_test (%d failures)\n", failures ? "FAILED" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
