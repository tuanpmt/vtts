/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 */
/* vtts_text_dot.h -- the sentence rule of a text mode for a dot before white space (internal): the
 * one vtts_text_to_ids_ex applies, shared with vtts_text_split_next so a long text is never cut where
 * the front-end would keep the sentence whole. */
#ifndef VTTS_TEXT_DOT_H
#define VTTS_TEXT_DOT_H

#include <stdint.h>

/* 1 when, in text mode lang (VTTS_LANG_*), the dot at cp[i - 1] followed by the white space at cp[i]
 * does not end a sentence; cp[0..n) is the text around it (the current sentence from its start, then
 * what follows). The rules are those of vtts_text_to_ids_ex: in every mode a dot after a Thai or Khmer
 * letter or before a lower-case Cyrillic word; tr ordinals; fi, el and da before a lower-case letter
 * or a digit; lo after a Lao letter; de (split_sentences_de) and nl, sv, no (scan_norm.split_sentences)
 * with their ordinals and abbreviations. A mode that is not compiled in gets the rules of every mode. */
int vtts_text_dot_continues(int lang, const uint32_t *cp, int n, int i);

#endif
