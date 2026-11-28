#include "ds5_voice.h"
#include <math.h>

enum { MAX_GAP = 1440, FADE = 144, HISTORY_MASK = 1023 };

static float past(const ds5_voice *v, unsigned distance) {
    return v->history[(v->head-distance) & HISTORY_MASK];
}

// Use one bounded, decimated correlation search at underrun onset (~3500 comparisons).
// Quiet or aperiodic speech decays quickly rather than acquiring a repeated buzz.
static unsigned pitch(const ds5_voice *v) {
    if (v->valid < 960) return 0;
    float best = 0.6f;
    unsigned period = 0;
    for (unsigned lag = 108; lag <= 736; lag += 4) {
        float sum = 0, power = 1e-7f;
        for (unsigned i = 1; i <= 216; i += 8) {
            float a = past(v,i), b = past(v,i+lag);
            sum += 2*a*b;
            power += a*a + b*b;
        }
        if (sum > best*power) { best = sum/power; period = lag; }
    }
    return period;
}

static float shaped(ds5_voice *v, float x) {
    // 135 Hz Butterworth high-pass, then an 8150 Hz peaking EQ, Q 1.55, -6 dB.
    double y = 0.987582134705*x + v->hp1;
    v->hp1 = -1.975164269410*x + 1.975010060086*y + v->hp2;
    v->hp2 = 0.987582134705*x - 0.975318478734*y;
    double z = 0.857734750508*y + v->eq1;
    v->eq1 = -0.690346879992*(y-z) + v->eq2;
    v->eq2 = 0.571849818762*y - 0.429584569270*z;
    float value = z*0.83;
    float mag = fabsf(value);
    return mag <= 0.72f ? value : copysignf(0.72f+0.17f*tanhf((mag-0.72f)/0.17f),value);
}

void ds5_voice_render(ds5_voice *v, float *out, uint32_t received, uint32_t frames) {
    for (uint32_t i = 0; i < frames; ++i) {
        float sample;
        if (i < received) {
            sample = isfinite(out[i]) ? out[i] : 0;
            if (v->missing) { v->recovery = FADE; v->missing = 0; }
            v->history[v->head++ & HISTORY_MASK] = sample;
            if (v->valid < 1024) ++v->valid;
            if (v->recovery) sample *= 1.0f - (float)v->recovery-- / FADE;
        } else {
            if (!v->missing) v->period = pitch(v);
            unsigned gap = v->missing;
            if (v->missing < MAX_GAP) ++v->missing;
            if (v->period && gap < MAX_GAP) {
                sample = past(v,v->period - gap%v->period) * (1.0f-(float)gap/MAX_GAP);
            } else {
                sample = gap < FADE && v->valid ? past(v,1)*(1.0f-(float)gap/FADE) : 0;
            }
        }
        out[i] = shaped(v,sample);
    }
}
