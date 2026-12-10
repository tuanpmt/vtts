/* SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 */
/* speaker.c -- playback: gain with a soft limiter, the stream buffer between synthesis and the
 * speaker task, the prebuffer / chunk size derived from the measured RTF, and a streaming resampler
 * (runtime/src/vtts_resample.c) for boards whose speaker cannot run at the model rate (e.g. an I2S
 * link fixed at 16 kHz). */
#include <math.h>

#include "app.h"
#include "bsp.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/task.h"
#include "vtts_resample.h"

#define OUT_RATE_TRY 22050
#define OUT_RATE_FALLBACK 16000

static const char *TAG = "speaker";

/* gain + soft limiter: linear below 0.7, smoothly saturating to 1.0 above */
static inline float shape(float v) {
    v *= g.gain;
    float a = fabsf(v);
    if (a <= 0.7f) return v;
    float over = (a - 0.7f) / 0.3f;
    float y = 0.7f + 0.3f * (over / (1.0f + over));
    return v < 0 ? -y : y;
}

/* Optional de-buzz post filter (console `debuzz DB`, default off): an RBJ high-shelf biquad at
 * DEBUZZ_HZ that lowers the band above it by DB dB, at the model rate, before gain and limiter.
 * With 6 dB it takes ~3.3 dB off 5-10 kHz and leaves 0-4 kHz within 0.03 dB. */
#define DEBUZZ_HZ 6000.0f
static float s_bq[5], s_bz[4]; /* b0 b1 b2 a1 a2; x1 x2 y1 y2 */

void speaker_filter_set(int db) {
    g.debuzz = db < 0 ? 0 : db > 12 ? 12 : db;
    if (!g.debuzz) return;
    float A = powf(10.0f, -(float)g.debuzz / 40.0f), w0 = 2.0f * (float)M_PI * DEBUZZ_HZ / (float)g.models[g.cur].sample_rate;
    float c = cosf(w0), al = sinf(w0) / 2.0f * sqrtf(2.0f), sa = 2.0f * sqrtf(A) * al; /* shelf slope S = 1 */
    float a0 = (A + 1) - (A - 1) * c + sa;
    s_bq[0] = A * ((A + 1) + (A - 1) * c + sa) / a0;
    s_bq[1] = -2.0f * A * ((A - 1) + (A + 1) * c) / a0;
    s_bq[2] = A * ((A + 1) + (A - 1) * c - sa) / a0;
    s_bq[3] = 2.0f * ((A - 1) - (A + 1) * c) / a0;
    s_bq[4] = ((A + 1) - (A - 1) * c - sa) / a0;
}

void speaker_filter_reset(void) {
    s_bz[0] = s_bz[1] = s_bz[2] = s_bz[3] = 0.0f;
    if (g.debuzz) speaker_filter_set(g.debuzz); /* the model (rate) may have changed */
}

static inline float debuzz(float x) {
    float y = s_bq[0] * x + s_bq[1] * s_bz[0] + s_bq[2] * s_bz[1] - s_bq[3] * s_bz[2] - s_bq[4] * s_bz[3];
    s_bz[1] = s_bz[0]; s_bz[0] = x; s_bz[3] = s_bz[2]; s_bz[2] = y;
    return y;
}

/* Model rate -> speaker rate converter, used only when the two differ. s_rs_rate is the model rate it
 * is set up for (0: none). The speaker task (streaming) and speaker_play_buffer (whole utterance) use
 * it one at a time: synthesis waits for the end of playback before the next utterance. */
static vtts_resampler s_rs;
static int s_rs_rate;

static int resampler_for(int model_rate) {
    if (s_rs_rate != model_rate) {
        s_rs_rate = vtts_resample_init(&s_rs, model_rate, g.out_rate) == 0 ? model_rate : 0;
        if (s_rs_rate) printf("speaker: resampling %d -> %d Hz\n", model_rate, g.out_rate);
        else printf("speaker: no resampler for %d -> %d Hz, linear interpolation\n", model_rate, g.out_rate);
    }
    return s_rs_rate == model_rate;
}

int speaker_can_stream(void) {
    const int sr = g.models[g.cur].sample_rate;
    if (!g.sb || !g.spk) return 0;
    return g.out_rate == sr || resampler_for(sr);
}

/* Write model-rate PCM to the speaker, through the resampler when the rates differ (rs). */
static int16_t s_rs_out[512];

static void speaker_out(int16_t *pcm, int n, int rs) {
    if (!rs) { bsp_speaker_write(pcm, n); return; }
    int piece = 256; /* input per call, so that the output fits s_rs_out (any ratio up to 4) */
    while (piece > 16 && vtts_resample_max_out(&s_rs, piece) > (int)(sizeof s_rs_out / sizeof s_rs_out[0])) piece /= 2;
    for (int i = 0; i < n; i += piece) {
        int m = vtts_resample_process(&s_rs, pcm + i, n - i < piece ? n - i : piece, s_rs_out);
        if (m) bsp_speaker_write(s_rs_out, m);
    }
}

/* End of an utterance: the last output samples (half a filter length) */
static void speaker_out_flush(void) {
    int m = vtts_resample_flush(&s_rs, s_rs_out); /* at most vtts_resample_max_out(0) < 128 samples */
    if (m) bsp_speaker_write(s_rs_out, m);
}

void speaker_init(void) {
    const int rates[2] = {OUT_RATE_TRY, OUT_RATE_FALLBACK};
    g.out_rate = bsp_speaker_open(rates, 2);
    if (!g.out_rate) { ESP_LOGE(TAG, "speaker init failed"); return; }
    g.spk = 1;
    bsp_speaker_set_vol(g.vol);
    printf("speaker: %d Hz\n", g.out_rate);
}

void speaker_stream(const float *pcm, long n) {
    static int16_t buf[1024];
    if (!g.t_first) g.t_first = esp_timer_get_time();
    for (long i = 0; i < n;) {
        int k = 0;
        if (g.debuzz)
            for (; k < 1024 && i < n; k++, i++) buf[k] = (int16_t)lrintf(shape(debuzz(pcm[i])) * 32767.0f);
        else
            for (; k < 1024 && i < n; k++, i++) buf[k] = (int16_t)lrintf(shape(pcm[i]) * 32767.0f);
        int64_t tb = esp_timer_get_time();
        xStreamBufferSend(g.sb, buf, sizeof(int16_t) * (size_t)k, portMAX_DELAY);
        g.blocked_us += esp_timer_get_time() - tb;
    }
}

void speaker_play_buffer(void) {
    long n = g.n < g.pcm_cap ? g.n : g.pcm_cap;
    if (!g.spk || !g.pcm || n == 0) return;
    const int sr = g.models[g.cur].sample_rate;
    static int16_t block[512];
    if (g.out_rate != sr && resampler_for(sr)) { /* band-limited resampling, then the limiter at the model rate */
        if (g.debuzz) speaker_filter_reset();
        vtts_resample_reset(&s_rs);
        for (long i = 0; i < n;) {
            int k = 0;
            for (; k < 256 && i < n; k++, i++) {
                float v = g.pcm[i] / 32767.0f;
                block[k] = (int16_t)lrintf(shape(g.debuzz ? debuzz(v) : v) * 32767.0f);
            }
            speaker_out(block, k, 1);
        }
        speaker_out_flush();
        return;
    }
    if (g.debuzz) { /* filter the kept copy at the model rate, then resample */
        speaker_filter_reset();
        for (long i = 0; i < n; i++) {
            float v = debuzz(g.pcm[i] / 32767.0f);
            v = v > 1.0f ? 1.0f : v < -1.0f ? -1.0f : v;
            g.pcm[i] = (int16_t)lrintf(v * 32767.0f);
        }
    }
    double step = (double)sr / g.out_rate, pos = 0.0;
    while (pos < n - 1) {
        int k = 0;
        for (; k < 512 && pos < n - 1; k++, pos += step) {
            long i = (long)pos;
            float f = (float)(pos - i), v = (g.pcm[i] * (1.0f - f) + g.pcm[i + 1] * f) / 32767.0f; /* linear resample */
            block[k] = (int16_t)lrintf(shape(v) * 32767.0f);
        }
        bsp_speaker_write(block, k);
    }
}

/* Prebuffer before playback starts: the smallest amount of audio, at a chunk boundary, after which
 * every later chunk is ready before playback reaches it. Simulated over the chunk schedule (first
 * chunk, then doubling up to the cap) with the measured RTF of the current model plus a margin. */
#define RTF_MARGIN 1.25f
#define PREBUF_SLACK_S 0.05f
static float prebuffer_sec(int cap) {
    const vtts_model *m = &g.models[g.cur];
    float fr = (float)m->hop / (float)m->sample_rate, r = g.rtf[g.cur] * RTF_MARGIN, A[64];
    int nk = 0, c = g.first < cap ? g.first : cap;
    for (float acc = 0.0f; nk < 64 && acc < 8.0f; c = 2 * c < cap ? 2 * c : cap) A[nk++] = acc += c * fr;
    for (int j = 0; j < nk; j++) {
        int ok = 1;
        for (int k = j + 1; k < nk && ok; k++) ok = r * A[k] + PREBUF_SLACK_S <= r * A[j] + A[k - 1];
        if (ok) return A[j];
    }
    return A[nk - 1];
}

/* Largest chunk (<= g.chunk) that still gives the smallest prebuffer: smaller chunks let a slow
 * model start sooner, larger ones are a little cheaper to synthesize. */
int speaker_chunk_cap(void) {
    static const int caps[] = {128, 96, 64, 48, 32};
    const int nc = (int)(sizeof caps / sizeof caps[0]);
    int best = caps[nc - 1] < g.chunk ? caps[nc - 1] : g.chunk;
    float best_s = prebuffer_sec(best);
    for (int i = 0; i < nc; i++) {
        if (caps[i] > g.chunk) continue;
        float s = prebuffer_sec(caps[i]);
        if (s < best_s - 1e-3f || (s < best_s + 1e-3f && caps[i] > best)) { best = caps[i]; best_s = s; }
    }
    return best;
}

size_t speaker_prebuffer_bytes(void) {
    return (size_t)(prebuffer_sec(speaker_chunk_cap()) * (float)g.models[g.cur].sample_rate) * sizeof(int16_t);
}

/* plays whatever the synthesizer streams (model rate; resampled when the speaker runs at another rate) */
static void speaker_task(void *arg) {
    (void)arg;
    static int16_t block[512];
    for (;;) {
        xSemaphoreTake(g.utt_start, portMAX_DELAY);
        /* synth_say checked speaker_can_stream(), which set up the resampler for this model */
        const int rs = g.out_rate != g.models[g.cur].sample_rate;
        if (rs) vtts_resample_reset(&s_rs);
        /* buffer enough of the new utterance (or all of it) before starting */
        while (xStreamBufferBytesAvailable(g.sb) < speaker_prebuffer_bytes() && !g.synth_done) vTaskDelay(pdMS_TO_TICKS(5));
        g.t_play = esp_timer_get_time();
        for (;;) {
            size_t got = xStreamBufferReceive(g.sb, block, sizeof block, pdMS_TO_TICKS(2));
            if (got) {
                if (g.spk) speaker_out(block, (int)(got / sizeof(int16_t)), rs);
                continue;
            }
            if (g.synth_done) { /* utterance finished */
                if (rs && g.spk) speaker_out_flush();
                break;
            }
            g.underruns++;          /* synthesis fell behind playback */
            while (!xStreamBufferBytesAvailable(g.sb) && !g.synth_done) vTaskDelay(pdMS_TO_TICKS(1));
        }
        xSemaphoreGive(g.utt_end);
    }
}

void speaker_start(void) {
    g.utt_start = xSemaphoreCreateBinary();
    g.utt_end = xSemaphoreCreateBinary();
    if (g.sb && g.spk) xTaskCreatePinnedToCore(speaker_task, "speaker", 4096, NULL, 10, NULL, 0);
}
