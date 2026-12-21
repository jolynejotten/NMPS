#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>   // PlaySoundA (link with -lwinmm)
#include <vector>
#include <functional>
#include <cmath>
#include <cstring>
#include <cstdlib>

// ###
// Sound Types
// ###
static const int   SOUND_SAMPLE_RATE = 44100;
static const float SOUND_PI = 3.14159265359f;

// One finished sound: a WAV file kept in memory
struct Sound {
    std::vector<unsigned char> wav;
};

// ###
// Helpers
// ###
static void sound_write_u16(unsigned char* p, unsigned short v) { memcpy(p, &v, 2); }
static void sound_write_u32(unsigned char* p, unsigned int v)   { memcpy(p, &v, 4); }

// ###
// Create a sound from a formula
//   seconds : how long it lasts
//   f(t)    : t is the time in seconds, return a value from -1 to 1
//   volume  : 0 to 1
// ###
Sound sound_create(float seconds, std::function<float(float)> f, float volume = 0.5f)
{
    int count = (int)(SOUND_SAMPLE_RATE * seconds);
    int fade = SOUND_SAMPLE_RATE / 100;   // 10 ms fade in/out, avoids clicks
    unsigned int dataSize = (unsigned int)(count * sizeof(short));

    Sound s;
    s.wav.assign(44 + dataSize, 0);
    unsigned char* b = s.wav.data();

    // WAV header (44 bytes): mono, 16 bit
    memcpy(b + 0, "RIFF", 4);
    sound_write_u32(b + 4, 36 + dataSize);
    memcpy(b + 8, "WAVE", 4);
    memcpy(b + 12, "fmt ", 4);
    sound_write_u32(b + 16, 16);
    sound_write_u16(b + 20, 1);                       // PCM
    sound_write_u16(b + 22, 1);                       // mono
    sound_write_u32(b + 24, SOUND_SAMPLE_RATE);
    sound_write_u32(b + 28, SOUND_SAMPLE_RATE * 2);
    sound_write_u16(b + 32, 2);
    sound_write_u16(b + 34, 16);
    memcpy(b + 36, "data", 4);
    sound_write_u32(b + 40, dataSize);

    short* samples = (short*)(b + 44);
    for (int i = 0; i < count; i++) {
        float t = (float)i / SOUND_SAMPLE_RATE;
        float v = f(t) * volume;

        if (v >  1.0f) v =  1.0f;
        if (v < -1.0f) v = -1.0f;

        if (i < fade)         v *= (float)i / fade;
        if (i > count - fade) v *= (float)(count - i) / fade;

        samples[i] = (short)(v * 32767.0f);
    }

    return s;
}

// ###
// Create a sound from a bytebeat expression
//   f(t) : t is a whole number counting up, the result is used as 0-255
//   rate : bytebeat sample rate, 8000 is the standard on the websites
// ###
Sound sound_create_bytebeat(float seconds, std::function<int(int)> f,
                            int rate = 8000, float volume = 0.5f)
{
    return sound_create(seconds, [=](float t) {
        int v = f((int)(t * rate)) & 255;
        return (v - 128) / 128.0f;
    }, volume);
}


// ###
// Voices: each one plays one sound, so sounds can overlap
// ###
static const int SOUND_VOICES = 512;   // how many sounds can play at once

struct SoundVoice {
    HWAVEOUT h = NULL;
    WAVEHDR  hdr = {};
};

static SoundVoice g_voices[SOUND_VOICES];

static bool sound_open_voice(SoundVoice& v)
{
    WAVEFORMATEX fmt = {};
    fmt.wFormatTag      = WAVE_FORMAT_PCM;
    fmt.nChannels       = 1;
    fmt.nSamplesPerSec  = SOUND_SAMPLE_RATE;
    fmt.wBitsPerSample  = 16;
    fmt.nBlockAlign     = 2;
    fmt.nAvgBytesPerSec = SOUND_SAMPLE_RATE * 2;

    return waveOutOpen(&v.h, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR;
}

// ###
// Play a sound (returns right away, can overlap other sounds)
// ###
void sound_play(const Sound& s)
{
    if (s.wav.size() <= 44) return;

    for (int i = 0; i < SOUND_VOICES; i++) {
        SoundVoice& v = g_voices[i];

        if (!v.h && !sound_open_voice(v)) continue;

        // Skip voices that are still playing
        if (v.hdr.dwFlags & WHDR_PREPARED) {
            if (!(v.hdr.dwFlags & WHDR_DONE)) continue;
            waveOutUnprepareHeader(v.h, &v.hdr, sizeof(WAVEHDR));
        }

        // Skip the 44 byte WAV header, send only the samples
        v.hdr = {};
        v.hdr.lpData = (LPSTR)(s.wav.data() + 44);
        v.hdr.dwBufferLength = (DWORD)(s.wav.size() - 44);

        waveOutPrepareHeader(v.h, &v.hdr, sizeof(WAVEHDR));
        waveOutWrite(v.h, &v.hdr, sizeof(WAVEHDR));
        return;
    }
    // All voices busy: the sound is dropped
}

void sound_stop()
{
    for (int i = 0; i < SOUND_VOICES; i++) {
        if (g_voices[i].h) waveOutReset(g_voices[i].h);
    }
}


// ###
// Sound Library: define sounds here, programs only play them
// ###
Sound& sound_beat()
{
    static Sound s = sound_create_bytebeat(30.0f, [](int t) {
        return 10*(t>>7|t|t>>6)+4*(t&t>>13|t>>6);
    }, 8000, 0.3f);
    return s;
}

Sound& sound_blip()
{
    static Sound s = sound_create(0.1f, [](float t) {
        return sinf(2 * SOUND_PI * 880 * t);
    }, 0.3f);
    return s;
}

Sound& sound_kick()
{
    static Sound s = sound_create(0.09f, [](float t) {
        const float startFreq = 110.0f;   // low start, less "pit"
        const float endFreq   = 50.0f;    // the boom
        const float sweep     = 60.0f;    // fast drop, done in about 0.05 s
        const float decay     = 55.0f;    // 5 / duration, silent right at the end
        const float drive     = 3.0f;     // distortion: more = tougher

        float phase = 2 * SOUND_PI * (endFreq * t +
                      (startFreq - endFreq) * (1.0f - expf(-sweep * t)) / sweep);

        // fundamental + octave for body, then squash it
        float body = sinf(phase) + 0.4f * sinf(2 * phase);
        return tanhf(drive * body) * expf(-decay * t);
    }, 0.25f);
    return s;
}

Sound& sound_buzz()
{
    static Sound s = sound_create(0.12f, [](float t) {
        const float freq  = 80.0f;    // lower = less raspy
        const float decay = 40.0f;    // 5 / duration
        const float drive = 1.2f;     // was 2.0, less distortion

        float p = 2 * SOUND_PI * freq * t;

        // a few harmonics, each quieter than the last (a saw has them all)
        float tone = sinf(p) + 0.45f * sinf(2 * p) + 0.2f * sinf(3 * p);

        float noise = (rand() / (float)RAND_MAX) * 2.0f - 1.0f;
        float v = 0.9f * tone + 0.03f * noise;   // noise was 0.2, now a hint

        return tanhf(drive * v) * expf(-decay * t);
    }, 0.14f);
    return s;
}
