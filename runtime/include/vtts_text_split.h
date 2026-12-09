/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 */
/* vtts_text_split.h -- sentence splitter for long text.
 *
 * vtts_text_to_ids_ex takes at most VTTS_TEXT_MAX_CP code points per call. A reader of a page or a
 * book splits the text first and calls the front-end once per chunk: the workspace stays bounded,
 * the first sentence can play while the rest is synthesized, and a stop request is seen between
 * chunks. No allocation, no locale: C99 on UTF-8 bytes. A dot before white space is judged by the
 * front-end's rule for the text mode (vtts_text.c), so the splitter links with the front-end. */
#ifndef VTTS_TEXT_SPLIT_H
#define VTTS_TEXT_SPLIT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Next chunk of UTF-8 text: returns the offset of its first byte (leading white space skipped) and
 * sets *len to its length in bytes, trailing white space excluded; *len == 0 when nothing is left.
 * The caller continues at text + offset + *len. lang is the text mode the chunks are read in
 * (VTTS_LANG_* of vtts_text.h, as in vtts_text_opts.lang).
 *
 * A chunk ends:
 * - after . ! ? an ellipsis (U+2026) or the Arabic ؟ ؛ ۔ (U+061F, U+061B, U+06D4), with any further
 *   terminators and closing quotes or brackets, followed by white space or the end of the text;
 * - right after a full-width or Indic terminator, no space needed: 。！？； (U+3002, U+FF01, U+FF1F,
 *   U+FF1B), the Devanagari । ॥ (U+0964, U+0965), the Khmer ។ ៕ (U+17D4, U+17D5) and the Burmese
 *   ။ (U+104B), with any closing quotes or brackets;
 * - at a line break.
 * A dot followed by white space does not end a chunk where vtts_text_to_ids_ex keeps the sentence
 * whole in mode lang: after a Thai or Khmer letter (พ.ศ. 2567) and before a lower-case Cyrillic word
 * (т. е.) in every mode; Turkish ordinals (5. sınıf); fi, el and da before a lower-case letter or a
 * digit (n. 50, den 5. marts); Lao after a Lao letter; the ordinals and abbreviations of de (am 3. Mai,
 * z. B.) and of nl, sv and no. The rule sees at most the 96 bytes before the dot and the 48 code points
 * after it. Decimals, times, versions and dotted abbreviations (3.5, 8.30, v0.11, TP.HCM) stay whole.
 *
 * The splitter may also end a chunk where the front-end would not (at a line break, after closing
 * quotes or an ellipsis, after a full-width terminator in the vi, en and auto modes): that only adds
 * a sentence break. Where it does not end a chunk (after ; for example), the front-end still splits
 * the chunk into its own sentences.
 *
 * A chunk is never longer than max_bytes (at least 4): it is cut right after a terminator whose
 * closing quotes would pass the limit, else after the last comma, semicolon, colon, full-width comma
 * or space within the limit, else at the limit on a UTF-8 boundary. */
size_t vtts_text_split_next(const char *text, size_t max_bytes, int lang, size_t *len);

#ifdef __cplusplus
}
#endif
#endif
