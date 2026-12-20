#pragma once
#include "common.h"
enum {
    S_CLICK, S_SELECT, S_BACK, S_HIT, S_BONE, S_SPLAT, S_BOOST, S_COIN, S_EXPLODE, S_SAW, S_SPRING,
    S_CHECK, S_WIN, S_DIE, S_HOP, S_EJECT, S_COUNT3, S_GO, S_PLACE, S_CRATE, S_SPIKE, S_COUNT
};
void audioInitSynth();
void audioMix(float* out, int frames);   /* interleaved stereo float */
void sfx(int id, float vol = 1.0f);
void audioEngine(int player, float rpm01, float vol);
void audioPlayMusic(int track);          /* -1 = stop */
void audioSetVolumes(float music, float effects);
