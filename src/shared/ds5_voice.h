// Causal 48 kHz mono processing. All state belongs to a single HAL input stream.
#pragma once
#include <stdint.h>
typedef struct {
    float history[1024];
    unsigned head, valid, period, missing, recovery;
    double hp1, hp2, eq1, eq2;
} ds5_voice;

void ds5_voice_render(ds5_voice *v, float *out, uint32_t received, uint32_t frames);
