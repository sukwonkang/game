#include "audio.h"

#include <AL/al.h>
#include <AL/alc.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

namespace {

constexpr std::size_t EFFECT_COUNT = static_cast<std::size_t>(SoundEffect::Count);
constexpr int SAMPLE_RATE = 22050;
constexpr float PI = 3.14159265358979323846f;

struct SoundSpec {
    float startHz;
    float endHz;
    float duration;
    float volume;
    int waveform;
};

constexpr std::array<SoundSpec, EFFECT_COUNT> SOUND_SPECS{{
    {520, 780, 0.12f, 0.24f, 0},
    {180, 120, 0.05f, 0.10f, 2},
    {420, 300, 0.11f, 0.20f, 1},
    {250, 130, 0.08f, 0.18f, 2},
    {300, 1100, 0.22f, 0.28f, 1},
    {480, 170, 0.15f, 0.25f, 2},
    {170, 90, 0.24f, 0.30f, 3},
    {260, 100, 0.32f, 0.32f, 3},
    {330, 780, 0.25f, 0.22f, 1},
    {260, 65, 0.65f, 0.35f, 3},
    {850, 1320, 0.12f, 0.20f, 0},
    {420, 980, 0.30f, 0.25f, 1},
    {500, 900, 0.30f, 0.25f, 0},
    {650, 300, 0.24f, 0.27f, 3},
    {350, 1200, 0.45f, 0.28f, 1},
    {170, 280, 0.42f, 0.27f, 3},
    {120, 420, 0.45f, 0.30f, 3},
    {650, 230, 0.10f, 0.22f, 2},
    {190, 95, 0.36f, 0.28f, 3},
    {850, 520, 0.23f, 0.25f, 1},
    {180, 900, 0.30f, 0.30f, 3},
    {500, 260, 0.24f, 0.24f, 2},
    {350, 620, 0.30f, 0.24f, 2},
    {600, 1000, 0.20f, 0.22f, 1},
    {480, 700, 0.10f, 0.16f, 0},
    {400, 260, 0.11f, 0.16f, 0},
    {500, 1300, 0.55f, 0.28f, 1}
}};

std::vector<ALshort> makeSamples(const SoundSpec& spec) {
    const auto sampleCount = static_cast<std::size_t>(spec.duration * SAMPLE_RATE);
    std::vector<ALshort> samples(sampleCount);
    for (std::size_t i = 0; i < sampleCount; i++) {
        float t = static_cast<float>(i) / SAMPLE_RATE;
        float progress = t / spec.duration;
        float frequency = spec.startHz + (spec.endHz - spec.startHz) * progress;
        float phase = 2.f * PI * frequency * t;
        float wave = std::sin(phase);
        if (spec.waveform == 1) wave = 0.72f * wave + 0.28f * std::sin(phase * 2.f);
        else if (spec.waveform == 2) wave = std::sin(phase) >= 0 ? 0.75f : -0.75f;
        else if (spec.waveform == 3) wave = 0.52f * wave + 0.26f * std::sin(phase * 2.7f) + 0.22f * std::sin(phase * 4.1f);
        float attack = std::min(1.f, t * 80.f);
        float release = std::min(1.f, (spec.duration - t) * 18.f);
        float decay = 1.f - 0.35f * progress;
        float value = wave * attack * release * decay * spec.volume;
        samples[i] = static_cast<ALshort>(std::clamp(value, -1.f, 1.f) * 32767.f);
    }
    return samples;
}

std::vector<ALshort> makeMusicSamples(int level, std::mt19937& rng) {
    const bool brightTheme = level <= 3;
    const bool atmosphericTheme = level <= 6;
    const std::array<int, 8> scale = brightTheme
        ? std::array<int, 8>{0, 2, 4, 5, 7, 9, 11, 12}
        : atmosphericTheme
            ? std::array<int, 8>{0, 3, 5, 7, 10, 12, 15, 17}
            : std::array<int, 8>{0, 2, 3, 5, 7, 8, 10, 12};
    const std::array<int, 4> progression = brightTheme
        ? std::array<int, 4>{0, 3, 4, 0}
        : atmosphericTheme
            ? std::array<int, 4>{0, 2, 4, 1}
            : std::array<int, 4>{0, 5, 3, 4};
    constexpr int scaleSize = 7;
    std::uniform_int_distribution<int> tempo(brightTheme ? 100 : atmosphericTheme ? 108 : 120,
                                             brightTheme ? 116 : atmosphericTheme ? 124 : 140);
    std::uniform_int_distribution<int> rootChoice(0, 4);
    std::uniform_int_distribution<int> noteStep(-2, 2);
    std::uniform_int_distribution<int> octaveChoice(0, 3);
    std::uniform_int_distribution<int> restChoice(0, 4);
    constexpr std::array<float, 5> roots{146.83f, 164.81f, 174.61f, 196.f, 220.f};
    const float bpm = static_cast<float>(tempo(rng));
    const float beatDuration = 60.f / bpm;
    constexpr int beatCount = 16;
    const float duration = beatDuration * beatCount;
    const float halfBeat = beatDuration * 0.5f;
    const float rootHz = roots[rootChoice(rng)];
    std::array<float, beatCount * 2> melodyFrequencies{};
    std::array<bool, beatCount * 2> melodyEnabled{};

    for (int step = 0; step < beatCount * 2; step++) {
        const int beat = step / 2;
        const int bar = beat / 4;
        const int degree = std::clamp(progression[bar] + noteStep(rng), 0, scaleSize - 1);
        const int octave = 1 + (octaveChoice(rng) == 0 ? 1 : 0);
        melodyFrequencies[step] = rootHz * std::pow(2.f, (12.f * octave + scale[degree]) / 12.f);
        melodyEnabled[step] = step % 8 == 0 || restChoice(rng) != 0;
    }

    const auto sampleCount = static_cast<std::size_t>(duration * SAMPLE_RATE);
    std::vector<ALshort> samples(sampleCount);
    for (std::size_t i = 0; i < sampleCount; i++) {
        const float t = static_cast<float>(i) / SAMPLE_RATE;
        const int beat = std::min(beatCount - 1, static_cast<int>(t / beatDuration));
        const float beatElapsed = t - beat * beatDuration;
        const int melodyStep = std::min(beatCount * 2 - 1, static_cast<int>(t / halfBeat));
        const float noteElapsed = t - melodyStep * halfBeat;
        const int bar = beat / 4;
        const int bassDegree = (progression[bar] + ((beat % 4) >= 2 ? 4 : 0)) % scaleSize;
        const float bassHz = rootHz * 0.5f * std::pow(2.f, scale[bassDegree] / 12.f);

        float value = 0.f;
        if (melodyEnabled[melodyStep] && noteElapsed < halfBeat * 0.9f) {
            const float envelope = std::min(1.f, noteElapsed * 75.f) * std::exp(-noteElapsed * 4.f);
            const float phase = 2.f * PI * melodyFrequencies[melodyStep] * noteElapsed;
            const float overtone = brightTheme ? 0.16f : atmosphericTheme ? 0.10f : 0.28f;
            value += (std::sin(phase) * (1.f - overtone) + std::sin(phase * 2.f) * overtone) * envelope * 0.16f;
        }

        const float bassEnvelope = std::min(1.f, beatElapsed * 55.f) * std::exp(-beatElapsed * 2.8f);
        value += std::sin(2.f * PI * bassHz * beatElapsed) * bassEnvelope * 0.11f;

        if (beat % 4 == 0 || beat % 4 == 2) {
            const float kickFrequency = 82.f - 38.f * std::min(1.f, beatElapsed / 0.18f);
            value += std::sin(2.f * PI * kickFrequency * beatElapsed) * std::exp(-beatElapsed * 19.f) * 0.12f;
        }
        if (beat % 4 == 1 || beat % 4 == 3)
            value += std::sin(2.f * PI * 4200.f * beatElapsed) * std::exp(-beatElapsed * 38.f) * 0.018f;

        const float fadeIn = std::min(1.f, t / 0.25f);
        const float fadeOut = std::min(1.f, (duration - t) / 0.35f);
        value *= fadeIn * fadeOut;
        samples[i] = static_cast<ALshort>(std::clamp(value, -1.f, 1.f) * 32767.f);
    }
    return samples;
}

}

struct Audio::Impl {
    ALCdevice* device = nullptr;
    ALCcontext* context = nullptr;
    std::array<ALuint, EFFECT_COUNT> buffers{};
    std::array<ALuint, EFFECT_COUNT> sources{};
    std::size_t buffersCreated = 0;
    std::size_t sourcesCreated = 0;
    ALuint musicBuffer = 0;
    ALuint musicSource = 0;
    int musicLevel = 1;
    std::mt19937 rng{std::random_device{}()};
    bool ready = false;
    bool musicAvailable = false;
    float volume = 1.f;

    void shutdown() {
        if (context) {
            alcMakeContextCurrent(context);
            if (musicSource) alDeleteSources(1, &musicSource);
            if (musicBuffer) alDeleteBuffers(1, &musicBuffer);
            if (sourcesCreated) alDeleteSources(static_cast<ALsizei>(sourcesCreated), sources.data());
            if (buffersCreated) alDeleteBuffers(static_cast<ALsizei>(buffersCreated), buffers.data());
            alcMakeContextCurrent(nullptr);
            alcDestroyContext(context);
            context = nullptr;
        }
        if (device) {
            alcCloseDevice(device);
            device = nullptr;
        }
        sourcesCreated = 0;
        buffersCreated = 0;
        musicSource = musicBuffer = 0;
        ready = false;
        musicAvailable = false;
    }
};

Audio::Audio() : impl(std::make_unique<Impl>()) {}

Audio::~Audio() {
    impl->shutdown();
}

bool Audio::init() {
    if (impl->ready) return true;
    impl->device = alcOpenDevice(nullptr);
    if (!impl->device) {
        std::fprintf(stderr, "Audio: could not open the default OpenAL device; sound is disabled.\n");
        return false;
    }
    impl->context = alcCreateContext(impl->device, nullptr);
    if (!impl->context || !alcMakeContextCurrent(impl->context)) {
        std::fprintf(stderr, "Audio: could not create an OpenAL context; sound is disabled.\n");
        impl->shutdown();
        return false;
    }

    for (std::size_t i = 0; i < EFFECT_COUNT; i++) {
        alGenBuffers(1, &impl->buffers[i]);
        if (alGetError() != AL_NO_ERROR) {
            std::fprintf(stderr, "Audio: could not allocate a sound buffer; sound is disabled.\n");
            impl->shutdown();
            return false;
        }
        impl->buffersCreated++;
        const auto samples = makeSamples(SOUND_SPECS[i]);
        alBufferData(impl->buffers[i], AL_FORMAT_MONO16, samples.data(),
                     static_cast<ALsizei>(samples.size() * sizeof(ALshort)), SAMPLE_RATE);
        if (alGetError() != AL_NO_ERROR) {
            std::fprintf(stderr, "Audio: could not upload sound data; sound is disabled.\n");
            impl->shutdown();
            return false;
        }
        alGenSources(1, &impl->sources[i]);
        if (alGetError() != AL_NO_ERROR) {
            std::fprintf(stderr, "Audio: could not allocate a sound source; sound is disabled.\n");
            impl->shutdown();
            return false;
        }
        impl->sourcesCreated++;
        alSourcei(impl->sources[i], AL_BUFFER, static_cast<ALint>(impl->buffers[i]));
        alSourcei(impl->sources[i], AL_SOURCE_RELATIVE, AL_TRUE);
        alSourcef(impl->sources[i], AL_ROLLOFF_FACTOR, 0.f);
        if (alGetError() != AL_NO_ERROR) {
            std::fprintf(stderr, "Audio: could not configure a sound source; sound is disabled.\n");
            impl->shutdown();
            return false;
        }
    }
    alGenSources(1, &impl->musicSource);
    if (alGetError() != AL_NO_ERROR) {
        std::fprintf(stderr, "Audio: could not allocate a music source; sound is disabled.\n");
        impl->shutdown();
        return false;
    }
    alSourcei(impl->musicSource, AL_SOURCE_RELATIVE, AL_TRUE);
    alSourcef(impl->musicSource, AL_ROLLOFF_FACTOR, 0.f);
    alSourcef(impl->musicSource, AL_GAIN, 0.65f);
    if (alGetError() != AL_NO_ERROR) {
        std::fprintf(stderr, "Audio: could not configure the music source; sound is disabled.\n");
        impl->shutdown();
        return false;
    }
    impl->musicAvailable = true;
    alListenerf(AL_GAIN, impl->volume);
    if (alGetError() != AL_NO_ERROR) {
        std::fprintf(stderr, "Audio: could not set the master volume; sound is disabled.\n");
        impl->shutdown();
        return false;
    }
    impl->ready = true;
    return true;
}

void Audio::play(SoundEffect effect) {
    if (!impl->ready) return;
    const auto index = static_cast<std::size_t>(effect);
    if (index >= EFFECT_COUNT) return;
    ALuint source = impl->sources[index];
    alSourceStop(source);
    alSourcePlay(source);
    if (alGetError() != AL_NO_ERROR)
        std::fprintf(stderr, "Audio: OpenAL could not play sound effect %zu.\n", index);
}

void Audio::startMusic(int level) {
    impl->musicLevel = std::max(1, level);
    if (!impl->ready || !impl->musicAvailable) return;

    const auto samples = makeMusicSamples(impl->musicLevel, impl->rng);
    ALuint nextBuffer = 0;
    alGenBuffers(1, &nextBuffer);
    if (alGetError() != AL_NO_ERROR) {
        std::fprintf(stderr, "Audio: could not allocate a music buffer.\n");
        impl->musicAvailable = false;
        return;
    }
    alBufferData(nextBuffer, AL_FORMAT_MONO16, samples.data(),
                 static_cast<ALsizei>(samples.size() * sizeof(ALshort)), SAMPLE_RATE);
    if (alGetError() != AL_NO_ERROR) {
        std::fprintf(stderr, "Audio: could not upload music data.\n");
        alDeleteBuffers(1, &nextBuffer);
        impl->musicAvailable = false;
        return;
    }

    alSourceStop(impl->musicSource);
    alSourcei(impl->musicSource, AL_BUFFER, 0);
    if (impl->musicBuffer) alDeleteBuffers(1, &impl->musicBuffer);
    impl->musicBuffer = nextBuffer;
    alSourcei(impl->musicSource, AL_BUFFER, static_cast<ALint>(impl->musicBuffer));
    alSourcePlay(impl->musicSource);
    if (alGetError() != AL_NO_ERROR) {
        std::fprintf(stderr, "Audio: could not start background music.\n");
        impl->musicAvailable = false;
    }
}

void Audio::updateMusic() {
    if (!impl->ready || !impl->musicAvailable) return;
    ALint state = AL_STOPPED;
    alGetSourcei(impl->musicSource, AL_SOURCE_STATE, &state);
    if (alGetError() != AL_NO_ERROR) {
        std::fprintf(stderr, "Audio: could not query background music state.\n");
        impl->musicAvailable = false;
        return;
    }
    if (state != AL_PLAYING) startMusic(impl->musicLevel);
}

void Audio::setVolume(float volume) {
    impl->volume = std::clamp(volume, 0.f, 1.f);
    if (!impl->ready) return;
    alListenerf(AL_GAIN, impl->volume);
    if (alGetError() != AL_NO_ERROR)
        std::fprintf(stderr, "Audio: OpenAL could not set the master volume.\n");
}

float Audio::volume() const {
    return impl->volume;
}
