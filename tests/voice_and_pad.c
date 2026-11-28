#include "../src/shared/ds5_voice.h"
#include "../src/engine/ds5_pad.h"
#undef NDEBUG
#include <assert.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

static float signal(double hz, unsigned t) {
    return 0.25f*sinf(2*3.141592653589793*hz*t/48000);
}

static double tone_power(double hz) {
    ds5_voice v = {0};
    double p = 0;
    for (unsigned i = 0; i < 48000; ++i) {
        float x = signal(hz,i);
        ds5_voice_render(&v,&x,1,1);
        if (i >= 24000) p += x*x;
    }
    return p;
}

int main(void) {
    float reference[5000], output[5000];
    ds5_voice a = {0}, b = {0};
    for (int i = 0; i < 5000; ++i) output[i] = reference[i] = signal(200,i);
    ds5_voice_render(&a,reference,2400,5000);
    for (unsigned i=0; i<5000;) {
        unsigned n = i+127>5000 ? 5000-i : 127;
        unsigned got = i>=2400 ? 0 : (2400-i<n ? 2400-i : n);
        ds5_voice_render(&b,output+i,got,n);
        i+=n;
    }
    assert(!memcmp(reference,output,sizeof output));
    double energy = 0;
    for (int i=2400; i<3456; ++i) energy += output[i]*output[i];
    assert(energy > 1 && fabs(output[4999]) < 1e-5);
    assert(fabs(10*log10(tone_power(8150)/tone_power(1500))+6.0)<0.5);
    memset(&a,0,sizeof a);
    ds5_voice_render(&a,output,0,5000);
    for (int i=0;i<5000;++i) assert(output[i]==0);
    uint8_t r[78]={0x31,1,1,2,3,4,0,0,17,0x28,0x10}, out[8]={0};
    assert(ds5_pad_snapshot(r,sizeof r,17,out));
    assert(!memcmp(out,(uint8_t[]){1,17,1,2,3,4,0x28,0x10},8));
    assert(ds5_pad_snapshot(r,sizeof r,18,out));
    assert(!memcmp(out,(uint8_t[]){1,18,1,2,3,4,0x28,0x10},8));
    r[11]=6; // touchpad and mute
    assert(ds5_pad_snapshot(r,78,19,out) && out[0]==1);
    r[11]=7;
    assert(ds5_pad_snapshot(r,78,20,out) && out[0]==0x81);
    r[1]=3; assert(!ds5_pad_snapshot(r,78,19,out));
    r[1]=1; assert(!ds5_pad_snapshot(r,77,19,out));
    r[9]=15; assert(!ds5_pad_snapshot(r,78,19,out));
    puts("Voice response, bounded underrun, callback partitions and pad/audio separation passed");
}
