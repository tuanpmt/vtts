import pytest

from vtts.frontend.normalize import normalize

CASES = [
    ("14/11/2026", "ngày mười bốn tháng mười một năm hai nghìn không trăm hai mươi sáu"),
    ("8:30", "tám giờ ba mươi phút"),
    ("8h", "tám giờ"),
    ("50%", "năm mươi phần trăm"),
    ("100.000đ", "một trăm nghìn đồng"),
    ("5 USD", "năm đô la"),
    ("5km", "năm ki lô mét"),
    ("25°C", "hai mươi lăm độ xê"),
    ("TP.HCM", "thành phố hồ chí minh"),
    ("ABC", "a bê xê"),
    ("wifi", "oai phai"),
    ("Xin chào, Việt Nam!", "xin chào , việt nam !"),
    ("ĐƯỜNG", "đường"),
    ("Bật đèn 😀 nhé", "bật đèn nhé"),
    ("Gửi tới a@b.com", "gửi tới a a còng bê chấm com"),
    ("Giá 3,5 triệu", "giá ba phẩy năm triệu"),
    ("Nhiệt độ -5 độ", "nhiệt độ âm năm độ"),
    ("“Xin chào” – bạn…", "xin chào , bạn ."),
    ("Q.1, P.Bến Nghé", "quận một , phường bến nghé"),
    ("Gọi 0912.345.678", "gọi không chín một hai ba bốn năm sáu bảy tám"),
    ("Tôi sinh ngày 2/9.", "tôi sinh ngày hai tháng chín ."),
    ("Điện thoại 0987 654 321.", "điện thoại không chín tám bảy sáu năm bốn ba hai một ."),
    ("2024-11-14", "ngày mười bốn tháng mười một năm hai nghìn không trăm hai mươi tư"),
    # product codes (upper-case letters + digits): digits one by one, S is "ét"
    ("ESP32-P4", "e ét pê ba hai pê bốn"),
    ("Chip ESP32-S3 chạy tốt.", "chip e ét pê ba hai ét ba chạy tốt ."),
    ("RTX3060", "e rờ tê ích xì ba không sáu không"),
    ("MP3", "em mờ pê ba"),
    ("4G", "bốn giê"),
    # not codes: mixed case, numbers on their own
    ("iPhone15", "i pê hát o en nờ e mười lăm"),
    ("COVID-19", "cô vít mười chín"),
    ("SOS", "ét o ét"),
    ("Smartphone và smarthome", "sờ mát phôn và sờ mát hôm"),
]


@pytest.mark.parametrize("text,expected", CASES, ids=[c[0] for c in CASES])
def test_normalize(text, expected):
    assert normalize(text) == expected


def test_idempotent():
    once = normalize("Hôm nay, 14/11/2026, trời 25°C; bạn có khoẻ không?")
    assert normalize(once) == once


@pytest.mark.parametrize("text", ["10²", "2³ là tám", "x ² y", "①"])
def test_superscript_and_circled_digits_do_not_crash(text):
    out = normalize(text)
    assert "²" not in out and "①" not in out


def test_ngay_ngay_in_prose_is_kept():
    assert normalize("ngày ngày người thợ già") == "ngày ngày người thợ già"


def test_tone_placement_is_canonical():
    assert normalize("hoà bình") == normalize("hòa bình")
    assert normalize("thuỷ") == normalize("thủy")
    assert normalize("khoẻ") == normalize("khỏe")


# Words that are not syllables: a Vietnamese-ized reading before spelling (normalize.approximate)
APPROX = [
    ("Đắk Lắk", "đắc lắc"),
    ("Đăk Nông", "đắc nông"),  # a stop final takes sắc
    ("Krông Búk", "cờ rông búc"),
    ("Krông Pắc", "cờ rông pắc"),
    ("Prông", "pờ rông"),
    ("Xtiêng", "xờ tiêng"),
    ("Mnông", "mờ nông"),
    ("Bru", "bờ ru"),
    ("Mát-xcơ-va", "mát xờ cơ va"),
    ("Jrai", "giờ rai"),
    ("Kwang", "quang"),
    ("clip", "cờ líp"),
    ("ĐẮK LẮK", "đắc lắc"),  # upper case with Vietnamese letters is a word
    # ASCII acronyms and words without a usable reading are still spelled
    ("KPI", "ca pê i"),
    ("USB", "u ét bê"),
    ("VTV", "vê tê vê"),
    ("smart", "ét em mờ a e rờ tê"),
    ("Đắkk", "đê a ca ca"),
    ("Strông", "sờ trông"),
    ("Mnkrông", "em mờ en nờ ca e rờ ô en nờ giê"),  # more than 3 consonants before the vowel
]


@pytest.mark.parametrize("text,expected", APPROX, ids=[c[0] for c in APPROX])
def test_approximate_before_spelling(text, expected):
    assert normalize(text) == expected


def test_approximated_words_are_syllables_and_not_reported_as_spelled():
    from vtts.frontend.normalize import spelled_words
    from vtts.frontend.syllable import parse_syllable

    text = "Đắk Lắk Krông Búk Xtiêng Mnông Bru Mát-xcơ-va Jrai Prông"
    assert spelled_words(text) == []
    assert all(parse_syllable(w) is not None for w in normalize(text).split())
