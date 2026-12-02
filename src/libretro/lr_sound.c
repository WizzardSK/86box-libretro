/*
 * 86Box libretro core: the sound backend.
 *
 * In place of OpenAL, as 86Box's sound backend "libretro" (snd_backend.c):
 * every source 86Box opens (each sound card's, music, wavetable, CD audio,
 * floppy and hard disk sounds, MIDI) gets a ring of its own at its own rate,
 * and hands its int16 stereo blocks to it. retro_run takes exactly one
 * frame's worth out of each, resampled to the output rate, and mixes them. A
 * source that is late gives silence for the part it is missing, and one that
 * runs ahead loses its oldest samples once its ring holds more than a quarter
 * of a second.
 */
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <86box/86box.h>
#include <86box/sound.h>
#include <86box/plat_unused.h>
#include "lr_core.h"

#define RING_FRAMES 16384 /* per source, a power of two; > 0.25 s at 49716 Hz */
#define MAX_BACKLOG(rate) ((rate) / 4)
#define MAX_SOURCES 32

typedef struct {
    float    l[RING_FRAMES];
    float    r[RING_FRAMES];
    uint64_t write; /* frames written so far */
    uint64_t read;  /* whole frames consumed */
    double   frac;  /* position between read and read + 1 */
    int      rate;
    int      used;
} source_ring_t;

static source_ring_t  *rings[MAX_SOURCES];
static pthread_mutex_t ring_lock = PTHREAD_MUTEX_INITIALIZER;

static void *
lr_backend_init(void)
{
    return (void *) 1; /* the rings are the state; non-NULL means opened */
}

static void
lr_backend_close(UNUSED(void *priv))
{
}

static void *
lr_backend_init_source(UNUSED(void *priv), const int sample_rate, UNUSED(int buffer_size))
{
    void *ret = NULL;

    pthread_mutex_lock(&ring_lock);
    for (int i = 0; i < MAX_SOURCES; i++) {
        if (rings[i] && rings[i]->used)
            continue;
        if (!rings[i])
            rings[i] = calloc(1, sizeof(source_ring_t));
        if (!rings[i])
            break;
        memset(rings[i], 0, sizeof(source_ring_t));
        rings[i]->rate = sample_rate;
        rings[i]->used = 1;
        ret            = rings[i];
        break;
    }
    pthread_mutex_unlock(&ring_lock);
    return ret;
}

static void
lr_backend_close_source(UNUSED(void *priv), void *src)
{
    pthread_mutex_lock(&ring_lock);
    if (src)
        ((source_ring_t *) src)->used = 0;
    pthread_mutex_unlock(&ring_lock);
}

/* size counts values (2 per frame); gain in dB */
static void
lr_backend_give_buffer(UNUSED(void *priv), void *src, const void *buf, const int size, const int gain)
{
    source_ring_t *ring = (source_ring_t *) src;

    if (!ring || (size <= 0) || !buf)
        return;

    const int    frames = size / 2;
    const float  factor = gain ? (float) pow(10.0, (double) gain / 20.0) / 32768.0f : 1.0f / 32768.0f;
    const int16_t *in   = (const int16_t *) buf;

    pthread_mutex_lock(&ring_lock);
    if (ring->used) {
        for (int i = 0; i < frames; i++) {
            const uint64_t pos = ring->write & (RING_FRAMES - 1);
            ring->l[pos]       = in[i * 2] * factor;
            ring->r[pos]       = in[i * 2 + 1] * factor;
            ring->write++;
        }
        /* Ahead by more than a quarter of a second: the oldest go */
        if ((ring->rate > 0) && ((ring->write - ring->read) > (uint64_t) MAX_BACKLOG(ring->rate))) {
            ring->read = ring->write - MAX_BACKLOG(ring->rate);
            ring->frac = 0.0;
        }
    }
    pthread_mutex_unlock(&ring_lock);
}

/* No microphone in the core: no input functions, so 86Box has none */
const sound_backend_t sound_backend_libretro = {
    .name          = "libretro",
    .internal_name = "libretro",
    .give_buffer   = lr_backend_give_buffer,
    .init_source   = lr_backend_init_source,
    .close_source  = lr_backend_close_source,
    .init          = lr_backend_init,
    .close         = lr_backend_close
};

void
lr_sound_reset(void)
{
    pthread_mutex_lock(&ring_lock);
    for (int i = 0; i < MAX_SOURCES; i++) {
        if (rings[i]) {
            rings[i]->write = rings[i]->read = 0;
            rings[i]->frac                   = 0.0;
        }
    }
    pthread_mutex_unlock(&ring_lock);
}

void
lr_sound_init(void)
{
    lr_sound_reset();
}

unsigned
lr_sound_mix(int16_t *out, unsigned frames, unsigned out_rate)
{
    static float mix[2 * 4096];

    if (frames > 4096)
        frames = 4096;
    memset(mix, 0, frames * 2 * sizeof(float));

    pthread_mutex_lock(&ring_lock);
    for (int src = 0; src < MAX_SOURCES; src++) {
        source_ring_t *ring = rings[src];
        if (!ring || !ring->used || (ring->rate <= 0))
            continue;
        const double step = (double) ring->rate / (double) out_rate;
        for (unsigned i = 0; i < frames; i++) {
            /* Linear between read and read + 1; silence past what was written */
            if ((ring->read + 1) < ring->write) {
                const uint64_t a = ring->read & (RING_FRAMES - 1);
                const uint64_t b = (ring->read + 1) & (RING_FRAMES - 1);
                const float    t = (float) ring->frac;
                mix[i * 2] += ring->l[a] + (ring->l[b] - ring->l[a]) * t;
                mix[i * 2 + 1] += ring->r[a] + (ring->r[b] - ring->r[a]) * t;
            }
            ring->frac += step;
            const uint64_t whole = (uint64_t) ring->frac;
            ring->frac -= (double) whole;
            ring->read += whole;
            if (ring->read > ring->write)
                ring->read = ring->write;
        }
    }
    pthread_mutex_unlock(&ring_lock);

    const float gain = sound_muted ? 0.0f : (float) pow(10.0, (double) sound_gain / 20.0);
    for (unsigned i = 0; i < frames * 2; i++) {
        float v = mix[i] * gain * 32767.0f;
        if (v > 32767.0f)
            v = 32767.0f;
        else if (v < -32768.0f)
            v = -32768.0f;
        out[i] = (int16_t) v;
    }
    return frames;
}
