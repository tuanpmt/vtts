import json
from pathlib import Path

from vtts.frontend.lang import sentence_lang, tag_words
from vtts.frontend.phoneme_set import TOKENS_V2, VOCAB_SIZE, token_to_id_v2
from vtts.frontend.text import text_to_ids, text_to_tokens

FIXTURE = Path(__file__).parents[1] / "fixtures" / "text_ids_v1.json"


def langs(text, mode="vi"):
    return [(w, l) for w, l in tag_words(text, mode) if l != "neutral"]


def test_tagging_in_vietnamese_mode():
    tags = dict(langs("Đã kết nối Bluetooth với AirPods."))
    assert tags["Bluetooth"] == "en" and tags["AirPods."] == "en"
    assert tags["Đã"] == "vi" and tags["kết"] == "vi" and tags["với"] == "vi"


def test_unaccented_vietnamese_stays_vietnamese():
    assert all(l == "vi" for _, l in langs("xin chao ban"))


def test_loanwords_and_acronyms_stay_vietnamese():
    tags = dict(langs("Bật wifi và cắm USB"))
    assert tags["wifi"] == "vi" and tags["USB"] == "vi"


def test_sentence_lang_auto():
    assert sentence_lang("Hôm nay trời đẹp quá.", "auto") == "vi"
    assert sentence_lang("The weather is nice today.", "auto") == "en"
    assert sentence_lang("Turn on the light.", "vi") == "vi"


def test_v1_path_unchanged():
    snap = json.loads(FIXTURE.read_text(encoding="utf-8"))
    for text, ids in snap.items():
        assert text_to_ids(text) == ids, text


def test_vietnamese_sentence_same_ids_in_v2():
    s = "Hôm nay là ngày 16/11, nhiệt độ 28 độ."
    assert text_to_ids(s, "vi") == text_to_ids(s)


def test_english_words_with_punctuation_are_not_spelled():
    toks = [t for ch in text_to_tokens("Wi-Fi, Apple's state-of-the-art phone.", "en") for t in ch]
    assert "EN:AE" in toks and "," in toks and "." in toks
    assert not any(t.startswith(("O:", "N:", "T")) for t in toks)


def test_numbers_follow_sentence_language():
    vi = [t for ch in text_to_tokens("iPhone 15 có giá 20 triệu", "vi") for t in ch]
    en = [t for ch in text_to_tokens("iPhone 15 costs $799", "en") for t in ch]
    assert "EN:AY" in vi and "T3" in vi            # "i" English, "mười lăm" Vietnamese
    assert not any(t.startswith("T") and t[1:].isdigit() for t in en)


def test_mixed_sentence_ids_in_range():
    ids = text_to_ids("Đã kết nối Bluetooth với AirPods, pin còn 80%.", "vi")
    flat = [i for ch in ids for i in ch]
    assert any(i >= VOCAB_SIZE for i in flat) and max(flat) < len(TOKENS_V2)
    assert all(ch[0] == token_to_id_v2("<bos>") and ch[-1] == token_to_id_v2("<eos>") for ch in ids)


def test_long_english_run_is_chunked_without_loss():
    text = " ".join(["information"] * 400)
    chunks = text_to_tokens(text, "en")
    assert all(len(c) + 2 <= 320 for c in chunks)
    assert sum(c.count("EN:F") for c in chunks) == 400


# URLs, e-mails and bare domains in the vi and auto modes (normalize.read_addresses): separators in
# Vietnamese, syllables in Vietnamese, pieces without a vowel spelled, other pieces in English.
ADDRESSES = [
    ("Truy cập https://www.google.com/search để tìm.",
     "Truy cập vê kép vê kép vê kép chấm google chấm com gạch chéo search để tìm."),
    ("Xem tại vnexpress.net nhé.", "Xem tại vnexpress chấm net nhé."),
    ("Mở youtube.com/watch?v=abc123 đi.", "Mở youtube chấm com gạch chéo watch đi."),
    ("Gửi cho tuan.pm@fpt.com.vn nhé.",
     "Gửi cho tuan chấm pê em mờ a còng ép pê tê chấm com chấm vê en nờ nhé."),
    ("Tải ở https://github.com/foo-bar/my_repo/releases.",
     "Tải ở github chấm com gạch chéo foo gạch ngang bar gạch chéo my gạch dưới repo gạch chéo releases."),
    ("Trang moh.gov.vn và v1.app nhé.", "Trang moh chấm gov chấm vê en nờ và vê một chấm áp nhé."),
    ("Vào (https://x.com/a), rồi www.Example.COM/Path/.",
     "Vào ( ích xì chấm com gạch chéo a ), rồi vê kép vê kép vê kép chấm example chấm com gạch chéo path."),
]


def test_read_addresses_text():
    from vtts.frontend.normalize import read_addresses

    assert read_addresses("Xem tại vnexpress.net nhé.").split() == "Xem tại vnexpress chấm net nhé.".split()
    # not addresses: numbers, unknown endings, file names
    for s in ("Phiên bản 2.5 nhé.", "abc.comx", "Node.js", "TP.HCM", "v.v."):
        assert read_addresses(s) == s


def test_addresses_read_as_words_in_vi_and_auto_modes():
    for text, spoken in ADDRESSES:
        for mode in ("vi", "auto"):
            assert text_to_tokens(text, mode) == text_to_tokens(spoken, mode), (text, mode)


def test_domain_tld_vn_is_spelled_not_the_abbreviation():
    assert text_to_tokens("Xem chinhphu.vn.", "vi") == text_to_tokens("Xem chinhphu chấm vê en nờ.", "vi")
    assert text_to_tokens("Xem chinhphu.vn.", "vi") != text_to_tokens("Xem chinhphu chấm việt nam.", "vi")


def test_english_sentence_with_url_in_auto_mode_is_english():
    text = "Visit google.com for more."
    assert text_to_tokens(text, "auto") == text_to_tokens(text, "en")


def test_vietnamese_abbreviations_in_vi_mode():
    pairs = [
        ("UBND và HĐND tỉnh.", "ủy ban nhân dân và hội đồng nhân dân tỉnh."),
        ("Theo NĐ-CP, Bộ GD&ĐT.", "Theo nghị định chính phủ, Bộ giáo dục và đào tạo."),
        ("ĐHQG và ĐH, THPT, THCS.", "đại học quốc gia và đại học, trung học phổ thông, trung học cơ sở."),
        ("BHXH, BHYT, CCCD, CMND, CSGT.",
         "bảo hiểm xã hội, bảo hiểm y tế, căn cước công dân, chứng minh nhân dân, cảnh sát giao thông."),
        ("Cty TNHH, UBMTTQ, ThS Lan.", "công ty trách nhiệm hữu hạn, ủy ban mặt trận tổ quốc, thạc sĩ Lan."),
    ]
    for text, spoken in pairs:
        assert text_to_tokens(text, "vi") == text_to_tokens(spoken, "vi"), text
    # acronyms read as letters stay spelled
    assert text_to_tokens("VTV, FPT, USB.", "vi") == text_to_tokens("vê tê vê, ép pê tê, u ét bê.", "vi")


def test_approximated_words_in_vi_mode():
    assert text_to_tokens("Đắk Lắk, Krông Búk, Mát-xcơ-va.", "vi") == \
        text_to_tokens("đắc lắc, cờ rông búc, mát xờ cơ va.", "vi")
