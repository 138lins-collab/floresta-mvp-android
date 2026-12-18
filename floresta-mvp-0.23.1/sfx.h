// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Floresta MVP contributors - veja o arquivo LICENSE
//
// sfx.h - efeitos sonoros discretos da interface, sintetizados (onda quadrada curta, estilo console dos anos 2000). Sem arquivos
// de audio. Se o dispositivo de audio nao abrir, tudo vira silencio.
#pragma once
#include <SDL2/SDL.h>
#include <cmath>
#include <cstdint>

namespace sfx {

enum Id { kNav, kSelect, kEquip, kDrop, kError, kOpen, kClose, kPick, kThunder };

struct Voice { float f0 = 0, f1 = 0, vol = 0, ph = 0; int pos = 0, len = 0, delay = 0; };
inline Voice gV[8];
inline SDL_AudioDeviceID gDev = 0;
constexpr int kRate = 22050;

inline void callback(void*, Uint8* out, int bytes) {
    int16_t* o = reinterpret_cast<int16_t*>(out);
    const int n = bytes / 2;
    for (int i = 0; i < n; ++i) {
        float acc = 0.0f;
        for (Voice& v : gV) {
            if (v.len == 0) continue;
            if (v.delay > 0) { --v.delay; continue; }
            const float t = float(v.pos) / float(v.len), f = v.f0 + (v.f1 - v.f0) * t;
            v.ph += f / float(kRate);
            v.ph -= std::floor(v.ph);
            const float env = (1.0f - t) * (t < 0.04f ? t / 0.04f : 1.0f);
            acc += (v.ph < 0.5f ? 1.0f : -1.0f) * v.vol * env;
            if (++v.pos >= v.len) v.len = 0;
        }
        acc = std::fmax(-1.0f, std::fmin(1.0f, acc));
        o[i] = int16_t(acc * 5500.0f);
    }
}

inline void init() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return;
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = kRate; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 512; want.callback = callback;
    gDev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (gDev) SDL_PauseAudioDevice(gDev, 0);
}
inline void shutdown() { if (gDev) { SDL_CloseAudioDevice(gDev); gDev = 0; } }

inline void tone(float f0, float f1, float ms, float vol, float delayMs = 0.0f) {
    for (Voice& v : gV)
        if (v.len == 0) {
            v.f0 = f0; v.f1 = f1; v.vol = vol; v.ph = 0; v.pos = 0;
            v.delay = int(delayMs * 0.001f * kRate);
            v.len = int(ms * 0.001f * kRate);
            return;
        }
}
inline void play(Id id) {
    if (!gDev) return;
    SDL_LockAudioDevice(gDev);
    switch (id) {
        case kNav:    tone(1180.0f, 1180.0f, 28.0f, 0.18f); break;
        case kSelect: tone(880.0f, 1320.0f, 70.0f, 0.24f); break;
        case kEquip:  tone(660.0f, 660.0f, 60.0f, 0.24f); tone(990.0f, 990.0f, 90.0f, 0.24f, 60.0f); break;
        case kDrop:   tone(520.0f, 260.0f, 120.0f, 0.24f); break;
        case kError:  tone(200.0f, 160.0f, 140.0f, 0.26f); break;
        case kOpen:   tone(440.0f, 880.0f, 130.0f, 0.22f); break;
        case kClose:  tone(880.0f, 440.0f, 110.0f, 0.22f); break;
        case kPick:   tone(780.0f, 1040.0f, 60.0f, 0.22f); tone(1300.0f, 1300.0f, 60.0f, 0.2f, 55.0f); break;
        case kThunder: tone(64.0f, 26.0f, 2200.0f, 0.34f); tone(47.0f, 21.0f, 2800.0f, 0.30f, 180.0f); tone(90.0f, 33.0f, 900.0f, 0.22f, 500.0f); break;   // trovao: rumor grave decrescente
    }
    SDL_UnlockAudioDevice(gDev);
}

}  // namespace sfx
