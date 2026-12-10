"""Raw Vietnamese text -> lowercase syllables and punctuation separated by single spaces.

Every word in the output parses with `parse_syllable`, so the result can always be
fed to `g2p`. Order: NFC, punctuation cleanup, abbreviations, emails/URLs, dates,
times, percent, currency, units, numbers, then per-word handling (keep valid
syllables, replace loanwords, spell everything else letter by letter).
"""

from __future__ import annotations

import re
import unicodedata

from .lexicon import ABBREVIATIONS, CURRENCIES, LETTER_NAMES, LOANWORDS, SYMBOLS, UNITS
from .numbers import read_digits, read_int, read_number_token
from .phoneme_set import PUNCTUATION
from .syllable import canonical_spelling, parse_syllable

_NUM = r"-?\d+(?:[.,]\d+)*"
_PUNCT_MAP = {"…": ".", "–": ",", "—": ","}
_DROP = "“”\"‘’'()[]{}«»"


def _sub(pattern: str, repl, text: str, flags: int = 0) -> str:
    return re.sub(pattern, lambda m: f" {repl(m)} ", text, flags=flags)


def _read_word_like(part: str) -> str:
    """Read one alphanumeric piece of an email/URL: syllable if valid, else spelled."""
    out = []
    for piece in re.findall(r"[^\W\d_]+|\d+", part):
        if piece.isdecimal():
            out.append(read_number_token(piece))
        elif any(ch.isalpha() for ch in piece):
            out.append(_word("".join(ch for ch in piece if ch.isalpha())))
    return " ".join(out)


def _read_address(m: re.Match) -> str:
    s = m.group(0)
    s = re.sub(r"^https?://", "", s)
    words = []
    for tok in re.split(r"([@./:?=&_-])", s):
        if not tok:
            continue
        sep = {"@": "a còng", ".": "chấm", "/": "gạch chéo", ":": "hai chấm", "-": "gạch ngang",
               "_": "gạch dưới", "?": "", "=": "bằng", "&": "và"}
        words.append(sep[tok] if tok in sep else _read_word_like(tok))
    return " ".join(w for w in words if w)


# ---- addresses in the bilingual (v2) vi and auto modes: read_addresses ----
# A URL (https?://..., www....), an e-mail or a bare domain (label(.label)*.TLD, optional /path)
# becomes words before tagging: separators in Vietnamese, each letter piece a Vietnamese syllable,
# spelled with Vietnamese letter names when it has no vowel (vn, fpt, www), else an English word
# (google, github). The C front-end has the same rules (runtime/src/vtts_text.c, read_addresses).
ADDRESS_TLDS = ("com", "net", "org", "vn", "edu", "gov", "io", "ai", "app", "dev", "co", "me", "info", "biz",
                "tv", "xyz")
ADDRESS_SEPARATORS = {".": "chấm", "/": "gạch chéo", "@": "a còng", "-": "gạch ngang", "_": "gạch dưới",
                      ":": "hai chấm", "+": "cộng"}
ADDRESS_TRAIL = ".,;:!?)]}\"'”’»…"
_LABEL = r"[A-Za-z0-9](?:[A-Za-z0-9-]*[A-Za-z0-9])?"
_ADDRESS = re.compile(
    r"[\w.+-]+@[\w-]+(?:\.[\w-]+)+"  # e-mail (as normalize(), so it finds no address left)
    r"|(?:https?://|www\.)\S+"  # URL
    rf"|(?<![\w.@/-]){_LABEL}(?:\.{_LABEL})*\.(?:{'|'.join(ADDRESS_TLDS)})(?![\w-])(?:/\S*)?")  # bare domain


def _address_piece(piece: str) -> str:
    if piece.isdecimal():
        return read_digits(piece)
    if not piece.isascii():
        return piece  # Vietnamese letters: read by the Vietnamese normalizer
    low = piece.lower()
    if parse_syllable(low) is not None:
        return low
    if not any(ch in "aeiouy" for ch in low):
        return _spell(low)
    return low  # tagged English


def _read_address_v2(m: re.Match) -> str:
    s = m.group(0)
    core = s.rstrip(ADDRESS_TRAIL)
    tail = s[len(core):]
    core = re.sub(r"^https?://", "", core)
    core = re.split(r"[?#]", core, maxsplit=1)[0].rstrip("/")
    words = []
    for tok in re.findall(r"[^\W\d_]+|\d+|.", core):
        if tok in ADDRESS_SEPARATORS:
            words.append(ADDRESS_SEPARATORS[tok])
        elif tok[0].isalnum():
            words.append(_address_piece(tok))
    return " " + " ".join(words) + tail + " "  # the trailing marks stay on the last word


def read_addresses(sentence: str) -> str:
    """A sentence with its URLs, e-mails and bare domains rewritten into words (v2 vi/auto modes)."""
    return _ADDRESS.sub(_read_address_v2, sentence)


_NGAY = r"(?P<pre>(?<!\w)[nN]gày\s+)?"


def _read_date(pre: str | None, d: int, mo: int, y: int | None) -> str:
    """Read a day/month(/year); a preceding "ngày" in the text is absorbed, not repeated."""
    prefix = (pre or "").strip()
    if 1 <= d <= 31 and 1 <= mo <= 12:
        year = f" năm {read_int(y)}" if y is not None else ""
        return f"ngày {read_int(d)} tháng {read_int(mo)}{year}"
    tail = f" {read_int(y)}" if y is not None else ""
    return f"{prefix} {read_int(d)} trên {read_int(mo)}{tail}".strip()


def _date3(m: re.Match) -> str:
    return _read_date(m.group("pre"), int(m.group("d")), int(m.group("m")), int(m.group("y")))


def _date2(m: re.Match) -> str:
    return _read_date(m.group("pre"), int(m.group("d")), int(m.group("m")), None)


def _time(m: re.Match) -> str:
    h, mi = int(m.group(1)), int(m.group(2))
    if h <= 24 and mi < 60:
        return f"{read_int(h)} giờ {read_int(mi)} phút"
    return f"{read_int(h)} {read_int(mi)}"


# Product codes: upper-case ASCII letters and digits with at least one of each, standing alone
# (ESP32, S3, RTX3060, MP3). Their digits are read one by one ("ESP32" -> "ESP ba hai"); the
# letters are spelled later as usual. See docs/frontend/pronunciation-rules.md.
PRODUCT_CODE = r"(?<!\w)(?=[A-Z0-9]*[A-Z])(?=[A-Z0-9]*[0-9])[A-Z0-9]+(?!\w)"


def _read_code(m: re.Match) -> str:
    return re.sub(r"[0-9]+", lambda d: f" {read_digits(d.group(0))} ", m.group(0))


def _spell(word: str) -> str:
    names = []
    for ch in word:
        base = ch if ch in LETTER_NAMES else unicodedata.normalize("NFD", ch)[0]
        if base in LETTER_NAMES:
            names.append(LETTER_NAMES[base])
    return " ".join(names)


# Approximate reading of a word that is not a syllable (ethnic-minority place names, old
# transliterations): Đắk -> đắc, Krông -> cờ rông, Xtiêng -> xờ tiêng, xcơ -> xờ cơ. A consonant
# peeled off an invalid onset cluster is read as its letter sound with "ờ" (onset spelling ->
# syllable). The C front-end has the same rules (runtime/src/vtts_text.c, approx_word).
ONSET_SOUNDS = {
    "ngh": "ngờ", "ng": "ngờ", "gh": "gờ", "ch": "chờ", "tr": "trờ", "th": "thờ", "ph": "phờ", "kh": "khờ",
    "nh": "nhờ", "b": "bờ", "c": "cờ", "k": "cờ", "q": "cờ", "d": "dờ", "đ": "đờ", "g": "gờ", "h": "hờ",
    "l": "lờ", "m": "mờ", "n": "nờ", "p": "pờ", "r": "rờ", "s": "sờ", "t": "tờ", "v": "vờ", "x": "xờ",
    "f": "phờ", "w": "vờ", "z": "dờ", "j": "giờ",
}
_APPROX_ALPHABET = frozenset("abcdđeghiklmnopqrstuvxyăâêôơưfjwz")
_APPROX_VOWELS = frozenset("aăâeêioôơuưy")
_TONE_MARK = {1: "", 2: "̀", 3: "́", 4: "̉", 5: "̃", 6: "̣"}
_STOP_CODAS = frozenset(("c", "ch", "p", "t"))


def _approx_syllable(base: str, tone: int) -> str | None:
    """base (no tone mark) + tone as one syllable; a stop final takes sắc unless it has nặng."""
    if not base:
        return None
    syl = parse_syllable(unicodedata.normalize("NFC", base + _TONE_MARK[tone]))
    if syl is None:
        return None
    if syl.coda in _STOP_CODAS and tone not in (3, 6):
        tone = 3
    return canonical_spelling(unicodedata.normalize("NFC", base + _TONE_MARK[tone]))


def _map_foreign(base: str) -> str:
    """f -> ph, j -> gi, z -> d, w -> qu after k/c/q, else u (an initial w is read as v already)."""
    out: list[str] = []
    for i, ch in enumerate(base):
        if ch == "f":
            out.append("ph")
        elif ch == "j":
            out.append("gi")
        elif ch == "z":
            out.append("d")
        elif ch == "w" and i > 0:
            if out[-1] in ("k", "c", "q"):
                out[-1] = "qu"
            else:
                out.append("u")
        else:
            out.append(ch)
    return "".join(out)


def _approx(base: str, tone: int) -> list[str] | None:
    syl = _approx_syllable(base, tone)
    if syl is not None:
        return [syl]
    if len(base) > 1 and base.endswith("k"):  # Đắk -> đắc, Búk -> búc
        got = _approx(base[:-1] + "c", tone)
        if got is not None:
            return got
    mapped = _map_foreign(base)
    if mapped != base:
        got = _approx(mapped, tone)
        if got is not None:
            return got
    v = next((i for i, ch in enumerate(base) if ch in _APPROX_VOWELS), None)
    if v is None or v == 0:
        return None
    head = base[:v]
    if len(head) > 3 or (head in ONSET_SOUNDS and head != "q"):  # a valid onset: the rhyme is what fails
        return None
    pre = next((head[:k] for k in (3, 2, 1) if head[:k] in ONSET_SOUNDS and head[:k] != "q"), head[0])
    rest = _approx(base[len(pre):], tone)
    if rest is None:
        return None
    return [ONSET_SOUNDS[pre], *rest]


def approximate(word: str) -> str | None:
    """Vietnamese-ized reading of a lower-case word that is not a syllable, or None."""
    decomposed = unicodedata.normalize("NFD", word)
    tone, kept = 1, []
    marks = {v: k for k, v in _TONE_MARK.items() if v}
    for ch in decomposed:
        if ch in marks:
            if tone != 1:
                return None
            tone = marks[ch]
        else:
            kept.append(ch)
    base = unicodedata.normalize("NFC", "".join(kept))
    if not base or any(c not in _APPROX_ALPHABET for c in base):
        return None
    got = _approx(base, tone)
    return " ".join(got) if got else None


def _word(word: str, spelled: list[str] | None = None) -> str:
    low = unicodedata.normalize("NFC", word.lower())
    if parse_syllable(low) is not None:
        return canonical_spelling(low)
    if low in LOANWORDS:
        return LOANWORDS[low]
    if not (word.isascii() and word.isupper() and len(word) > 1):  # ASCII acronyms are spelled
        approx = approximate(low)
        if approx is not None:
            return approx
    if spelled is not None:
        spelled.append(low)
    return _spell(low)


def _expand(text: str) -> str:
    for src, dst in _PUNCT_MAP.items():
        text = text.replace(src, dst)
    text = text.translate({ord(c): " " for c in _DROP})

    for abbr in sorted(ABBREVIATIONS, key=len, reverse=True):
        tail = "" if abbr.endswith(".") else r"(?!\w)"
        text = re.sub(rf"(?<!\w){re.escape(abbr)}{tail}", f" {ABBREVIATIONS[abbr]} ", text)

    text = _sub(PRODUCT_CODE, _read_code, text)
    text = _sub(r"[\w.+-]+@[\w-]+(?:\.[\w-]+)+", _read_address, text)
    text = _sub(r"(?:https?://|www\.)[^\s]+", _read_address, text)
    text = _sub(r"(?<![\d.])0\d{2,3}[. ]?\d{3}[. ]?\d{3,4}(?!\d|\.\d)",
                lambda m: read_digits(re.sub(r"\D", "", m.group(0))), text)
    text = _sub(rf"{_NGAY}(?<!\d)(?P<y>\d{{4}})-(?P<m>\d{{2}})-(?P<d>\d{{2}})(?!\d)", _date3, text)
    text = _sub(rf"{_NGAY}(?<!\d)(?P<d>\d{{1,2}})/(?P<m>\d{{1,2}})/(?P<y>\d{{4}})(?!\d)", _date3, text)
    text = _sub(rf"{_NGAY}(?<![\d/])(?P<d>\d{{1,2}})/(?P<m>\d{{1,2}})(?![\d/])", _date2, text)
    text = _sub(r"(?<!\d)(\d{1,2})[:h](\d{2})(?!\d)", _time, text)
    text = _sub(r"(?<!\d)(\d{1,2})h(?!\w)", lambda m: f"{read_int(int(m.group(1)))} giờ", text)
    text = _sub(rf"(?<![\w.,])({_NUM})\s?%",
                lambda m: f"{read_number_token(m.group(1))} phần trăm", text)
    text = _sub(rf"\$\s?({_NUM})", lambda m: f"{read_number_token(m.group(1))} đô la", text)
    cur = "|".join(sorted((re.escape(c) for c in CURRENCIES), key=len, reverse=True))
    text = _sub(rf"(?<![\w.,])({_NUM})\s?({cur})(?!\w)",
                lambda m: f"{read_number_token(m.group(1))} {CURRENCIES[m.group(2).lower()]}",
                text, flags=re.IGNORECASE)
    text = _sub(rf"(?<![\w.,])({_NUM})\s?\$",
                lambda m: f"{read_number_token(m.group(1))} đô la", text)
    units = "|".join(sorted((re.escape(u) for u in UNITS), key=len, reverse=True))
    text = _sub(rf"(?<![\w.,])({_NUM})\s?({units})(?!\w)",
                lambda m: f"{read_number_token(m.group(1))} {UNITS[m.group(2)]}", text)
    # split letter/digit runs: iPhone15 -> iPhone 15, A4 -> A 4
    text = re.sub(r"(?<=[^\W\d_])(?=\d)|(?<=\d)(?=[^\W\d_])", " ", text)
    text = _sub(rf"(?<![\w.,])({_NUM})(?![\w])", lambda m: read_number_token(m.group(1)), text)
    for sym, name in SYMBOLS.items():
        text = text.replace(sym, f" {name} ")
    return text


def spelled_words(text: str) -> list[str]:
    """Words that normalize() would read letter by letter (unknown loanwords, abbreviations)."""
    spelled: list[str] = []
    _normalize(text, spelled)
    return spelled


def normalize(text: str) -> str:
    return _normalize(text, None)


def _normalize(text: str, spelled: list[str] | None) -> str:
    text = unicodedata.normalize("NFC", text)
    text = _expand(text)
    for p in PUNCTUATION:
        text = text.replace(p, f" {p} ")
    out: list[str] = []
    for raw in text.split():
        if raw in PUNCTUATION:
            if out and out[-1] not in PUNCTUATION:
                out.append(raw)
            continue
        for piece in re.findall(r"[^\W\d_]+|\d+", raw):
            if piece.isdecimal():
                out.extend(read_number_token(piece).split())
                continue
            letters = "".join(ch for ch in piece if ch.isalpha())
            if letters:
                out.extend(_word(letters, spelled).split())
    return " ".join(out)
