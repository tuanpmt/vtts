/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 */
/* vtts_text_split.h -- sentence splitter for long text.
 *
 * vtts_text_to_ids_ex takes at most VTTS_TEXT_MAX_CP code points per call. A reader of a page or a
 * book splits the text first and calls the front-end once per chunk: the workspace stays bounded,
 * the first sentence can play while the rest is synthesized, and a stop request is seen between
 * chunks. No allocation, no locale: pure C99 on UTF-8 bytes. */
#ifndef VTTS_TEXT_SPLIT_H
#define VTTS_TEXT_SPLIT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Next chunk of UTF-8 text: returns the offset of its first byte (leading white space skipped) and
 * sets *len to its length in bytes, trailing white space excluded; *len == 0 when nothing is left.
 * The caller continues at text + offset + *len.
 * A chunk ends after . ! ? or an ellipsis (U+2026), with any further terminators and closing quotes
 * or brackets, followed by white space or the end of the text; after a full-width terminator
 * (U+3002, U+FF01, U+FF1F, U+FF1B) with no space needed; or at a line break. Decimals, times,
 * versions and dotted abbreviations (3.5, 8.30, v0.11, TP.HCM) stay whole. A chunk is never longer
 * than max_bytes (at least 4): it is cut after the last comma, semicolon, colon, full-width comma or
 * space within the limit, else at the limit on a UTF-8 boundary. */
size_t vtts_text_split_next(const char *text, size_t max_bytes, size_t *len);

#ifdef __cplusplus
}
#endif
#endif
