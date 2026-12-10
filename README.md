# vtts

[🇻🇳](https://huggingface.co/tuanpm/vtts/tree/main/vi-en-nu-10 "Vietnamese") [🇬🇧](https://huggingface.co/tuanpm/vtts/tree/main/en-nu-en "English") [🇨🇳](https://huggingface.co/tuanpm/vtts/tree/main/zh-en-nu-zh "Chinese") [🇰🇷](https://huggingface.co/tuanpm/vtts/tree/main/ko-en-nu-ko "Korean") [🇯🇵](https://huggingface.co/tuanpm/vtts/tree/main/ja-en-nu-ja "Japanese") [🇪🇸](https://huggingface.co/tuanpm/vtts/tree/main/es-en-nu-es "Spanish") [🇧🇷](https://huggingface.co/tuanpm/vtts/tree/main/pt-en-nu-pt "Portuguese (Brazil)") [🇮🇩](https://huggingface.co/tuanpm/vtts/tree/main/id-en-nu-id "Indonesian") [🇮🇳](https://huggingface.co/tuanpm/vtts/tree/main/hi-en-nu-hi "Hindi") [🇹🇭](https://huggingface.co/tuanpm/vtts/tree/main/th-en-nu-th "Thai")

**Tiny bilingual text-to-speech that runs entirely on ESP32 microcontrollers.** Text in, speech out of the speaker: no cloud, no network, no Linux. Text normalization, pronunciation, an int8 neural voice and the vocoder all run on the chip, in 1.2–2.6 MB of flash, faster than real time on the ESP32-P4, the ESP32-S3 and the ESP32-S31. Voices read English alone (`nu-en`) or one main language + English, including sentences that mix both ("このWi-Fiはpasswordが必要ですか？"). Free for personal, research and educational use (source-available, noncommercial license); [commercial licenses](#license) are available.

🌐 [Website with audio samples](https://tuanpmt.github.io/vtts/) · 🤗 [Models on Hugging Face](https://huggingface.co/tuanpm/vtts) · 📚 [Documentation](docs/README.md)

## Released voices

<!-- BEGIN:released -->
| Language pair | Voice | Size M / S | RTF ESP32-P4 M / S | RTF ESP32-S3 M / S | Download |
|---|---|---|---|---|---|
| 🇬🇧 English (American) | `nu-en` (female) | 2.6 MB / 1.2 MB | 0.28 / 0.19 | 0.57 / 0.33 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/en-nu-en) |
| 🇻🇳 🇬🇧 Vietnamese + English | `nam-1` (male) | 2.6 MB / 1.2 MB | 0.26 / 0.18 | 0.57 / 0.32 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/vi-en-nam-1) |
| 🇻🇳 🇬🇧 Vietnamese + English | `nu-10` (female) | 2.6 MB / 1.2 MB | 0.27 / 0.18 | 0.55 / 0.31 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/vi-en-nu-10) |
| 🇻🇳 🇬🇧 Vietnamese + English | `nu-en` (Vietnamese + English, native English) | 2.6 MB / 1.2 MB | 0.28 / 0.19 | 0.57 / 0.32 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/vi-en-nu-en) |
| 🇰🇷 🇬🇧 Korean + English | `nu-ko` (female) | 2.6 MB / 1.2 MB | 0.26 / 0.18 | 0.57 / 0.32 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/ko-en-nu-ko) |
| 🇨🇳 🇬🇧 Chinese (Mandarin) + English | `nu-zh` (female) | 2.6 MB / 1.2 MB | 0.27 / 0.18 | 0.56 / 0.32 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/zh-en-nu-zh) |
| 🇯🇵 🇬🇧 Japanese + English | `nu-ja` (female) | 2.6 MB / 1.2 MB | 0.26 / 0.17 | 0.54 / 0.31 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/ja-en-nu-ja) |
| 🇧🇷 🇬🇧 Portuguese (Brazil) + English | `nu-pt` (female) | 2.6 MB / 1.2 MB | 0.28 / 0.19 | 0.57 / 0.32 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/pt-en-nu-pt) |
| 🇮🇩 🇬🇧 Indonesian + English | `nu-id` (female) | 2.6 MB / 1.2 MB | 0.27 / 0.18 | 0.56 / 0.32 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/id-en-nu-id) |
| 🇮🇳 🇬🇧 Hindi + English | `nu-hi` (female) | 2.6 MB / 1.2 MB | 0.27 / 0.19 | 0.58 / 0.32 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/hi-en-nu-hi) |
| 🇪🇸 🇬🇧 Spanish + English | `nu-es` (female) | 2.6 MB / 1.2 MB | 0.28 / 0.19 | 0.57 / 0.33 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/es-en-nu-es) |
| 🇹🇭 🇬🇧 Thai + English | `nu-th` (female) | 2.6 MB / 1.2 MB | 0.27 / 0.18 | 0.56 / 0.32 | [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0) · [HF](https://huggingface.co/tuanpm/vtts/tree/main/th-en-nu-th) |
<!-- END:released -->

**ESP32-S31** (Metalio E-INK4-Plus, rev v0.0 chip, two cores, since v0.12.0): RTF M 0.40 / S 0.26, measured with `nu-10` (the vi-en `nu-en`: M 0.40–0.41 / S 0.27); the other voices have the same size and are expected to run alike.

Each voice has a quality model (M) and a lite model (S, faster, less CPU and flash); both run on every chip. **v0.14.0** carries the same 24 model files as v0.13.0 (the current M and S of every voice) under the new noncommercial license, so the latest release has every model. RTF is synthesis time over audio time (below 1 is faster than real time). Quality, samples and the planned pairs: [docs/voices.md](docs/voices.md).

## Quick start

1. Install [ESP-IDF v6.1.1](https://docs.espressif.com/projects/esp-idf/) and clone this repository.
2. Download the two model files of one voice from [v0.14.0](https://github.com/tuanpmt/vtts/releases/tag/v0.14.0), which has the current models of every voice (or from the Hugging Face folder in the table):
   ```bash
   gh release download v0.14.0 -R tuanpmt/vtts -p 'vtts-en-*' -D models   # English (nu-en)
   ```
3. Build and flash, lite model first:
   ```bash
   cd firmware/esp32
   BOARD=esp32-p4-nano ./build.sh ../../models/vtts-en-nuen-s-v0.11.q8.vtts ../../models/vtts-en-nuen-m-v0.11.q8.vtts -p PORT flash monitor
   ```
   `BOARD` is `esp32-p4-86-panel-eth-2ro` (default), `esp32-p4-nano`, `esp32-s3-touch-lcd-2.8`, `echoear` or `metalio-eink4-plus` (ESP32-S31, needs ESP-IDF v6.1.1). `build.sh` picks the text front-end from the models and embeds the lexicons they need.
4. Type a sentence on the serial console and press Enter: the board speaks it. `model s` / `model m` switches the model; the other commands are in the [firmware README](firmware/esp32/README.md#serial-console).

## How it works

```mermaid
flowchart LR
    T["Text"] --> F["Front-end per language<br/>(normalizer + G2P, C)"]
    F --> S["Student model<br/>(duration, acoustic, Vocos + iSTFT)"]
    S --> R["int8 runtime<br/>(C99, SIMD, 2 cores)"]
    R --> P["PCM → speaker"]
```

Each word is read by the front-end of its language (main language or English), in C on the chip and parity-tested against the Python version used for training. A 0.8–1.8M-parameter student, distilled from a ~24M-parameter VITS teacher trained only on speech synthesized from a designed voice, runs in a malloc-free int8 runtime that streams audio as it is generated. Details: [docs/architecture.md](docs/architecture.md).

## Documentation

| Topic | Where |
|---|---|
| Voices, quality per pair, audio samples, planned pairs | [docs/voices.md](docs/voices.md) |
| On-chip speed, latency, memory | [docs/reports/performance.md](docs/reports/performance.md) |
| Evaluation reports | [en](docs/reports/en-student-eval.md), [vi-en](docs/reports/bilingual-student-eval.md), [ko-en](docs/reports/ko-student-eval.md), [zh-en](docs/reports/zh-student-eval.md), [ja-en](docs/reports/ja-student-eval.md), [pt-en](docs/reports/pt-student-eval.md), [id-en](docs/reports/id-student-eval.md), [hi-en](docs/reports/hi-student-eval.md), [es-en](docs/reports/es-student-eval.md), [th-en](docs/reports/th-student-eval.md) |
| Firmware, boards, serial console | [firmware/esp32/README.md](firmware/esp32/README.md) |
| C runtime API | [runtime/README.md](runtime/README.md) |
| Model file format | [docs/model-format.md](docs/model-format.md) |
| Pronunciation rules and dictionaries | [docs/frontend/pronunciation-rules.md](docs/frontend/pronunciation-rules.md) |
| Architecture, training a voice, repository layout | [docs/architecture.md](docs/architecture.md) |
| Roadmap | [docs/roadmap.md](docs/roadmap.md) |
| Release history | [CHANGELOG.md](CHANGELOG.md) |
| Contributing (tests, new language or board) | [CONTRIBUTING.md](CONTRIBUTING.md) |

## Used in

- **[Recab](https://recab.ai)**: e-ink learning devices for students (Recab Lite on the ESP32-S3, Recab Plus on the ESP32-S31) that read books aloud in Vietnamese and English on the device, offline, with vtts.

Shipping vtts in a product? Open an issue to be listed here.

## License

vtts is **source-available**, free for noncommercial use:

- **Code** (runtime, firmware, front-ends, training scripts, documentation): [PolyForm Noncommercial 1.0.0](LICENSE). Personal projects, research, teaching, schools and nonprofits can use, change and share it.
- **Models** (the released `.vtts` files) and audio samples: [CC BY-NC 4.0](LICENSE-MODELS.md). Credit "vtts by Tuan PM". Their teachers are trained from random initialization only on audio generated with VoxCPM2 (Apache-2.0) from designed voices, not cloned from real people. Label audio from these models as AI-generated.
- **Commercial use** (in a product you sell, a paid service, or a company's own operations) needs a commercial license: write to tuanpm@live.com with the product, the chips and the expected volume.
- **Earlier versions:** v0.13.0 and earlier were released under Apache-2.0, and copies obtained under those terms keep it. The license changed with v0.14.0.
- **Third-party parts** keep their own licenses: code derived from Piper/VITS is MIT, the CMU Pronouncing Dictionary BSD, and the other lexicon sources are listed in [NOTICE](NOTICE).
- **Built with Claude Code:** much of this project was written with [Claude Code](https://claude.com/claude-code) by Anthropic, directed and reviewed by the maintainer; such commits carry a `Co-Authored-By: Claude` trailer.
