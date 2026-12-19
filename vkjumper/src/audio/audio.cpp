#include "audio.h"

#include <AL/al.h>
#include <AL/alc.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {

constexpr std::size_t EFFECT_COUNT = static_cast<std::size_t>(SoundEffect::Count);
constexpr int SAMPLE_RATE = 22050;
constexpr int MUSIC_SAMPLE_RATE = 24000;
constexpr float PI = 3.14159265358979323846f;
constexpr float EFFECT_SOURCE_GAIN = 0.20f;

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
    {500, 1300, 0.55f, 0.28f, 1},
    {1350, 220, 0.18f, 0.26f, 3},
    {610, 1060, 0.30f, 0.24f, 1},
    {190, 72, 0.17f, 0.26f, 3},
    {760, 320, 0.19f, 0.23f, 0},
    {120, 640, 0.42f, 0.28f, 3},
    {190, 68, 0.22f, 0.34f, 3},
    {96, 44, 0.32f, 0.32f, 3},
    {1200, 520, 0.14f, 0.20f, 2},
    {180, 520, 0.44f, 0.14f, 0},
    {240, 92, 0.34f, 0.20f, 3},
    {84, 330, 0.58f, 0.20f, 1},
    {1050, 1620, 0.10f, 0.18f, 0},
    {310, 1260, 0.52f, 0.28f, 1}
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
        const float harmonic = 0.22f * std::sin(phase * 2.01f) +
                               0.10f * std::sin(phase * 3.97f);
        unsigned int noiseBits = static_cast<unsigned int>(i) + 0x9e3779b9u;
        noiseBits ^= noiseBits >> 16;
        noiseBits *= 0x7feb352du;
        noiseBits ^= noiseBits >> 15;
        const float noise = static_cast<float>(noiseBits & 0xffffu) / 32767.5f - 1.f;
        const float transient = noise * std::exp(-t * 54.f) *
                                (spec.waveform == 3 ? 0.22f : 0.07f);
        wave = wave * 0.72f + harmonic + transient;
        float attack = std::min(1.f, t * 80.f);
        float release = std::min(1.f, (spec.duration - t) * 18.f);
        float decay = 1.f - 0.35f * progress;
        float value = wave * attack * release * decay * spec.volume;
        samples[i] = static_cast<ALshort>(std::clamp(value, -1.f, 1.f) * 32767.f);
    }
    return samples;
}

float midiHz(float note) {
    return 440.f * std::pow(2.f, (note - 69.f) / 12.f);
}

struct SoftSawTable {
    static constexpr int SIZE = 4096;
    std::array<float, SIZE + 1> table{};

    SoftSawTable() {
        float peak = 0.f;
        for (int i = 0; i < SIZE; i++) {
            const float phase = 2.f * PI * static_cast<float>(i) / SIZE;
            float value = 0.f;
            for (int harmonic = 1; harmonic <= 16; harmonic++) {
                value += std::sin(phase * static_cast<float>(harmonic)) /
                         std::pow(static_cast<float>(harmonic), 1.45f);
            }
            table[i] = value;
            peak = std::max(peak, std::fabs(value));
        }
        if (peak > 0.f) {
            for (int i = 0; i < SIZE; i++) table[i] /= peak;
        }
        table[SIZE] = table[0];
    }

    float sample(float phase) const {
        phase -= std::floor(phase);
        const float x = phase * SIZE;
        const int index = static_cast<int>(x);
        const float fraction = x - static_cast<float>(index);
        return table[index] + (table[index + 1] - table[index]) * fraction;
    }
};

const SoftSawTable& softSawTable() {
    static const SoftSawTable table;
    return table;
}

float musicEnvelope(float t, float duration, float attack, float release) {
    const float rise = attack > 0.f ? std::clamp(t / attack, 0.f, 1.f) : 1.f;
    const float fall = release > 0.f
        ? std::clamp((duration - t) / release, 0.f, 1.f) : 1.f;
    return rise * fall;
}

struct MusicNote {
    float start = 0.f;
    float duration = 0.f;
    float frequency = 0.f;
    float gain = 0.f;
    float pan = 0.f;
    int voice = 0;  // 0 pad, 1 bass, 2 felt piano, 3 bowed string, 4 bell, 5 kick
    float attack = 0.01f;
    float release = 0.2f;
};

void addMusicNote(std::vector<float>& left, std::vector<float>& right,
                  const MusicNote& note) {
    const int total = static_cast<int>(left.size());
    const int begin = std::max(0, static_cast<int>(note.start * MUSIC_SAMPLE_RATE));
    const int end = std::min(total, static_cast<int>(
        (note.start + note.duration) * MUSIC_SAMPLE_RATE));
    if (begin >= end) return;

    const float panAngle = (std::clamp(note.pan, -1.f, 1.f) + 1.f) * PI * 0.25f;
    const float panL = std::cos(panAngle);
    const float panR = std::sin(panAngle);
    const float sampleRate = static_cast<float>(MUSIC_SAMPLE_RATE);
    const SoftSawTable& table = softSawTable();

    if (note.voice == 0) {  // warm detuned string pad
        float phaseL = 0.f, phaseC = 0.f, phaseR = 0.f;
        const float incL = note.frequency * 0.9962f / sampleRate;
        const float incC = note.frequency / sampleRate;
        const float incR = note.frequency * 1.0038f / sampleRate;
        const float lfoRate = 0.10f + 0.025f * std::fmod(note.start, 0.9f);
        for (int i = begin; i < end; i++) {
            const float t = static_cast<float>(i - begin) / sampleRate;
            const float env = musicEnvelope(t, note.duration, note.attack, note.release);
            const float lfo = 0.82f + 0.18f *
                std::sin(2.f * PI * lfoRate * t + note.start);
            const float value = (table.sample(phaseL) * 0.46f +
                                 table.sample(phaseC) * 0.58f +
                                 table.sample(phaseR) * 0.46f) *
                                env * lfo * note.gain;
            left[i] += value * panL;
            right[i] += value * panR;
            phaseL += incL;
            phaseC += incC;
            phaseR += incR;
        }
    } else if (note.voice == 1) {  // rounded sub bass
        float phase = 0.f, phase2 = 0.f;
        const float inc = note.frequency / sampleRate;
        const float inc2 = note.frequency * 2.f / sampleRate;
        for (int i = begin; i < end; i++) {
            const float t = static_cast<float>(i - begin) / sampleRate;
            const float env = musicEnvelope(t, note.duration, note.attack, note.release) *
                              (0.62f + 0.38f * std::exp(-t * 1.4f));
            float value = std::sin(2.f * PI * phase) +
                          0.22f * std::sin(2.f * PI * phase2);
            value = std::tanh(value * 1.35f) * env * note.gain;
            left[i] += value * panL;
            right[i] += value * panR;
            phase += inc;
            phase2 += inc2;
        }
    } else if (note.voice == 2) {  // felt piano / soft FM pluck
        for (int i = begin; i < end; i++) {
            const float t = static_cast<float>(i - begin) / sampleRate;
            const float env = musicEnvelope(t, note.duration, note.attack, note.release) *
                              std::exp(-t * 2.6f);
            const float modulator = 0.55f * std::exp(-t * 5.f) *
                std::sin(2.f * PI * note.frequency * t);
            float value = std::sin(2.f * PI * note.frequency * t + modulator);
            value += 0.18f * std::sin(2.f * PI * note.frequency * 2.003f * t) *
                     std::exp(-t * 6.f);
            value += 0.08f * std::sin(2.f * PI * note.frequency * 3.002f * t) *
                     std::exp(-t * 9.f);
            value *= env * note.gain;
            left[i] += value * panL;
            right[i] += value * panR;
        }
    } else if (note.voice == 3) {  // bowed string melody
        float phase1 = 0.f, phase2 = 0.f;
        const float inc = note.frequency / sampleRate;
        for (int i = begin; i < end; i++) {
            const float t = static_cast<float>(i - begin) / sampleRate;
            const float vibrato = 1.f + 0.0045f *
                std::sin(2.f * PI * 5.2f * t + note.start * 1.7f);
            const float env = musicEnvelope(t, note.duration, note.attack, note.release) *
                              (0.72f + 0.28f *
                               std::sin(2.f * PI * 0.23f * t + note.start));
            float value = table.sample(phase1) * 0.62f +
                          table.sample(phase2) * 0.38f;
            value += 0.14f * std::sin(2.f * PI * phase1 * 2.f);
            value += 0.20f * std::sin(2.f * PI * phase1 * 4.f);
            value += 0.12f * std::sin(2.f * PI * phase1 * 6.f);
            value += 0.07f * std::sin(2.f * PI * phase1 * 8.f);
            value *= env * note.gain;
            left[i] += value * panL;
            right[i] += value * panR;
            phase1 += inc * vibrato;
            phase2 += inc * 1.0035f * vibrato;
        }
    } else if (note.voice == 4) {  // distant bell
        for (int i = begin; i < end; i++) {
            const float t = static_cast<float>(i - begin) / sampleRate;
            const float env = musicEnvelope(t, note.duration, note.attack, note.release) *
                              std::exp(-t * 1.7f);
            float value = std::sin(2.f * PI * note.frequency * t) +
                          0.35f * std::sin(2.f * PI * note.frequency * 2.01f * t) +
                          0.16f * std::sin(2.f * PI * note.frequency * 3.99f * t);
            value *= env * note.gain;
            left[i] += value * panL;
            right[i] += value * panR;
        }
    } else {  // soft heartbeat kick
        float phase = 0.f;
        for (int i = begin; i < end; i++) {
            const float t = static_cast<float>(i - begin) / sampleRate;
            const float frequency = 42.f + 62.f * std::exp(-t * 20.f);
            phase += frequency / sampleRate;
            const float env = musicEnvelope(t, note.duration, note.attack, note.release) *
                              std::exp(-t * 6.2f);
            const float value = std::sin(2.f * PI * phase) * env * note.gain;
            left[i] += value * panL;
            right[i] += value * panR;
        }
    }
}

struct MusicReverb {
    static constexpr int COMB_COUNT = 4;
    std::array<std::vector<float>, COMB_COUNT> combs;
    std::array<int, COMB_COUNT> combPos{};
    std::array<float, COMB_COUNT> combStore{};
    std::array<std::vector<float>, 2> allpasses;
    std::array<int, 2> allpassPos{};

    explicit MusicReverb(int extraDelay) {
        constexpr std::array<int, COMB_COUNT> delays{{1168, 1213, 1118, 1067}};
        for (int i = 0; i < COMB_COUNT; i++)
            combs[i].assign(static_cast<std::size_t>(delays[i] + extraDelay), 0.f);
        allpasses[0].assign(static_cast<std::size_t>(169 + extraDelay), 0.f);
        allpasses[1].assign(static_cast<std::size_t>(417 + extraDelay), 0.f);
    }

    float process(float in) {
        float out = 0.f;
        for (int i = 0; i < COMB_COUNT; i++) {
            const int pos = combPos[i];
            const float delayed = combs[i][pos];
            combStore[i] = delayed * 0.72f + combStore[i] * 0.28f;
            combs[i][pos] = in + combStore[i] * 0.80f;
            combPos[i] = (pos + 1) % static_cast<int>(combs[i].size());
            out += delayed;
        }
        out *= 0.25f;
        for (int j = 0; j < 2; j++) {
            const int pos = allpassPos[j];
            const float delayed = allpasses[j][pos];
            const float next = -out + delayed;
            allpasses[j][pos] = out + delayed * 0.5f;
            out = next;
            allpassPos[j] = (pos + 1) % static_cast<int>(allpasses[j].size());
        }
        return out;
    }
};

std::vector<ALshort> makeMusicSamples(int level, unsigned int variation) {
    constexpr int bars = 8;
    const float bpm = 72.f + static_cast<float>((level - 1) % 3) * 2.f;
    const float beat = 60.f / bpm;
    const float barLength = beat * 4.f;
    const float duration = barLength * bars;
    const int frames = static_cast<int>(duration * MUSIC_SAMPLE_RATE);
    const int tailFrames = static_cast<int>(2.2f * MUSIC_SAMPLE_RATE);
    std::vector<float> left(static_cast<std::size_t>(frames + tailFrames), 0.f);
    std::vector<float> right(static_cast<std::size_t>(frames + tailFrames), 0.f);

    static constexpr int chordA[8][4] = {
        {50, 53, 57, 64},  // Dm9
        {46, 50, 53, 57},  // Bbmaj7
        {41, 45, 48, 55},  // Fmaj9
        {48, 55, 62, 64},  // Cadd9
        {43, 46, 50, 53},  // Gm7
        {45, 50, 52, 55},  // A7sus4
        {46, 50, 53, 64},  // Bbmaj7#11
        {45, 50, 52, 57}   // Asus4
    };
    static constexpr int chordB[8][4] = {
        {50, 53, 57, 64},  // Dm9
        {46, 50, 53, 57},  // Bbmaj7
        {43, 46, 50, 53},  // Gm7
        {45, 50, 52, 57},  // Asus4
        {41, 45, 48, 55},  // Fmaj9
        {48, 55, 62, 64},  // Cadd9
        {46, 50, 53, 57},  // Bbmaj7
        {45, 50, 52, 55}   // A7sus4
    };
    const auto& chords = level % 2 == 0 ? chordB : chordA;
    const int shift = (level - 1) % 5;
    const float melodyPan = variation % 2 == 0 ? 0.10f : -0.08f;

    std::vector<MusicNote> notes;
    notes.reserve(180);
    const auto addNote = [&notes](float start, float durationSeconds,
                                  float frequency, float gain, float pan,
                                  int voice, float attack, float release) {
        notes.push_back(MusicNote{start, durationSeconds, frequency, gain,
                                  pan, voice, attack, release});
    };

    for (int bar = 0; bar < bars; bar++) {
        const float barStart = static_cast<float>(bar) * barLength;
        for (int tone = 0; tone < 4; tone++) {
            const float frequency = midiHz(
                static_cast<float>(chords[bar][tone] + shift));
            const float pan = -0.52f + 0.35f * static_cast<float>(tone);
            addNote(barStart - (bar == 0 ? 0.f : 0.08f), barLength + 0.9f,
                    frequency, 0.036f, pan, 0, 1.05f, 1.35f);
        }
        // A soft upper octave halo keeps the chord bed open and airy.
        addNote(barStart, barLength * 0.9f,
                midiHz(static_cast<float>(chords[bar][3] + shift + 12)),
                0.012f, 0.34f, 0, 1.4f, 1.5f);
        if (bar % 2 == 0) {
            const float frequency = midiHz(
                static_cast<float>(chords[bar][0] + shift + 24));
            addNote(barStart + beat * 0.5f, barLength * 0.8f, frequency,
                    0.010f, bar % 4 == 0 ? -0.35f : 0.35f, 0, 1.6f, 1.6f);
        }
        // A quiet glassy octave above the chord keeps the air open without
        // adding any square-wave retro edge.
        addNote(barStart + beat * 0.25f, barLength * 0.86f,
                midiHz(static_cast<float>(chords[bar][3] + shift + 24)),
                0.0075f, bar % 2 == 0 ? -0.30f : 0.30f, 0, 1.55f, 1.55f);

        const int rootMidi = chords[bar][0] + shift - 12;
        const int rootNote = rootMidi < 33 ? rootMidi + 12 : rootMidi;
        addNote(barStart, barLength * 0.94f, midiHz(static_cast<float>(rootNote)),
                0.070f, 0.f, 1, 0.035f, 0.22f);
        const int fifthMidi = chords[bar][2] + shift - 12;
        const int fifthNote = fifthMidi < 33 ? fifthMidi + 12 : fifthMidi;
        addNote(barStart + beat * 2.f, beat * 1.7f,
                midiHz(static_cast<float>(fifthNote)), 0.026f, 0.f, 1,
                0.05f, 0.25f);
    }

    static constexpr int pianoBeats[8][2] = {
        {0, 2}, {0, 2}, {0, 2}, {1, 3},
        {0, 2}, {1, 3}, {0, 2}, {0, -1}
    };
    for (int bar = 0; bar < bars; bar++) {
        for (int slot = 0; slot < 2; slot++) {
            const int beatIndex = pianoBeats[bar][slot];
            if (beatIndex < 0) continue;
            const int tone = (bar + beatIndex) % 4;
            const float start = static_cast<float>(bar) * barLength +
                                static_cast<float>(beatIndex) * beat;
            const int midi = chords[bar][tone] + shift + 12;
            addNote(start, 2.1f, midiHz(static_cast<float>(midi)), 0.040f,
                    tone % 2 == 0 ? -0.28f : 0.28f, 2, 0.006f, 0.35f);
            if (slot == 1) {
                const int highMidi = chords[bar][(tone + 1) % 4] + shift + 24;
                addNote(start + beat * 0.5f, 1.8f,
                        midiHz(static_cast<float>(highMidi)), 0.018f,
                        tone % 2 == 0 ? 0.34f : -0.34f, 2, 0.004f, 0.3f);
            }
        }
    }

    struct MelodyEvent {
        float bar;
        float beat;
        float length;
        int midi;
    };
    static constexpr MelodyEvent melody[] = {
        {1.f, 0.f, 2.f, 69}, {1.f, 2.f, 2.f, 65},
        {2.f, 0.f, 2.5f, 67}, {2.f, 2.5f, 1.5f, 64},
        {3.f, 0.f, 2.f, 65}, {3.f, 2.f, 2.f, 62},
        {4.f, 0.f, 2.f, 70}, {4.f, 2.f, 2.f, 69},
        {5.f, 0.f, 1.5f, 67}, {5.f, 1.5f, 0.5f, 64},
        {5.f, 2.f, 2.f, 62},
        {6.f, 0.f, 2.f, 65}, {6.f, 2.f, 1.f, 64}, {6.f, 3.f, 1.f, 62},
        {7.f, 0.f, 3.6f, 62}
    };
    for (const MelodyEvent& event : melody) {
        const float start = event.bar * barLength + event.beat * beat;
        addNote(start, event.length * beat * 0.96f,
                midiHz(static_cast<float>(event.midi + shift)),
                0.085f, melodyPan, 3, 0.22f, 0.45f);
    }

    addNote(1.f * barLength + beat * 3.5f, 3.2f,
            midiHz(static_cast<float>(69 + shift + 12)), 0.026f, 0.30f,
            4, 0.01f, 0.5f);
    addNote(5.f * barLength + beat * 3.5f, 3.2f,
            midiHz(static_cast<float>(65 + shift + 12)), 0.022f, -0.30f,
            4, 0.01f, 0.5f);
    static constexpr int shimmerBars[] = {2, 5, 7};
    for (int bar : shimmerBars) {
        addNote(static_cast<float>(bar) * barLength + beat * 1.5f, 2.4f,
                midiHz(static_cast<float>(chords[bar][3] + shift + 36)),
                0.022f, bar % 2 == 0 ? 0.38f : -0.38f, 4, 0.02f, 0.8f);
    }

    for (int bar = 0; bar < bars; bar++) {
        const float barStart = static_cast<float>(bar) * barLength;
        addNote(barStart, 0.9f, 52.f, 0.055f, 0.f, 5, 0.004f, 0.3f);
        if (bar == 2 || bar == 3 || bar == 6 || bar == 7) {
            addNote(barStart + beat * 2.f, 0.8f, 52.f, 0.034f, 0.f, 5,
                    0.004f, 0.3f);
        }
    }

    for (const MusicNote& note : notes) addMusicNote(left, right, note);

    MusicReverb reverbL(0);
    MusicReverb reverbR(17);
    float sendLowL = 0.f, sendLowR = 0.f;
    for (int i = 0; i < frames + tailFrames; i++) {
        const float dryL = left[i];
        const float dryR = right[i];
        // Keep the low end tight: send only the upper body into the hall.
        sendLowL += (dryL - sendLowL) * 0.073f;
        sendLowR += (dryR - sendLowR) * 0.073f;
        const float wetL = reverbL.process(dryL - sendLowL);
        const float wetR = reverbR.process(dryR - sendLowR);
        left[i] = dryL * 0.86f + wetL * 0.40f;
        right[i] = dryR * 0.86f + wetR * 0.40f;
    }

    // Fold the hall tail of the final bar back over the opening bars. Every
    // voice attacks from zero at t=0, so the previous tail continues seamlessly
    // into the new cycle instead of leaving a dip at the loop point.
    std::vector<float> loopL(static_cast<std::size_t>(frames), 0.f);
    std::vector<float> loopR(static_cast<std::size_t>(frames), 0.f);
    for (int i = 0; i < frames; i++) {
        loopL[i] = left[i];
        loopR[i] = right[i];
        if (i < tailFrames) {
            const float tailFade = 0.5f + 0.5f *
                std::cos(PI * static_cast<float>(i) / static_cast<float>(tailFrames));
            loopL[i] += left[frames + i] * tailFade;
            loopR[i] += right[frames + i] * tailFade;
        }
    }

    float peak = 0.f;
    for (int i = 0; i < frames; i++) {
        peak = std::max(peak, std::fabs(loopL[i]));
        peak = std::max(peak, std::fabs(loopR[i]));
    }
    const float gain = peak > 1e-6f ? 0.34f / peak : 1.f;
    std::vector<ALshort> samples(static_cast<std::size_t>(frames) * 2);
    for (int i = 0; i < frames; i++) {
        const float valueL = std::clamp(loopL[i] * gain, -1.f, 1.f);
        const float valueR = std::clamp(loopR[i] * gain, -1.f, 1.f);
        samples[static_cast<std::size_t>(i) * 2] =
            static_cast<ALshort>(valueL * 32767.f);
        samples[static_cast<std::size_t>(i) * 2 + 1] =
            static_cast<ALshort>(valueR * 32767.f);
    }
    return samples;
}

}

struct Audio::Impl {
    ALCdevice* device = nullptr;
    ALCcontext* context = nullptr;
    std::array<ALuint, EFFECT_COUNT> buffers{};
    std::array<ALuint, EFFECT_COUNT> sources{};
    std::array<unsigned int, EFFECT_COUNT> effectVariations{};
    std::size_t buffersCreated = 0;
    std::size_t sourcesCreated = 0;
    ALuint musicBuffer = 0;
    ALuint musicSource = 0;
    int musicLevel = 1;
    unsigned int musicVariation = 0;
    bool ready = false;
    bool musicAvailable = false;
    bool enabled = true;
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
        alSourcef(impl->sources[i], AL_GAIN, EFFECT_SOURCE_GAIN);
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
    alSourcef(impl->musicSource, AL_GAIN, 0.42f);
    if (alGetError() != AL_NO_ERROR) {
        std::fprintf(stderr, "Audio: could not configure the music source; sound is disabled.\n");
        impl->shutdown();
        return false;
    }
    impl->musicAvailable = true;
    alListenerf(AL_GAIN, impl->enabled ? impl->volume : 0.f);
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
    constexpr std::array<float, 5> pitchOffsets{0.96f, 1.f, 1.035f, 0.985f, 1.06f};
    const unsigned int variation = impl->effectVariations[index]++;
    alSourcef(source, AL_PITCH, pitchOffsets[variation % pitchOffsets.size()]);
    alSourceStop(source);
    alSourcePlay(source);
    if (alGetError() != AL_NO_ERROR)
        std::fprintf(stderr, "Audio: OpenAL could not play sound effect %zu.\n", index);
}

void Audio::startMusic(int level) {
    impl->musicLevel = std::max(1, level);
    if (!impl->ready || !impl->musicAvailable) return;

    const auto samples = makeMusicSamples(impl->musicLevel, impl->musicVariation++);
    ALuint nextBuffer = 0;
    alGenBuffers(1, &nextBuffer);
    if (alGetError() != AL_NO_ERROR) {
        std::fprintf(stderr, "Audio: could not allocate a music buffer.\n");
        impl->musicAvailable = false;
        return;
    }
    alBufferData(nextBuffer, AL_FORMAT_STEREO16, samples.data(),
                 static_cast<ALsizei>(samples.size() * sizeof(ALshort)),
                 MUSIC_SAMPLE_RATE);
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
    if (state != AL_PLAYING) {
        // Loop the already uploaded score instead of re-synthesizing it, so
        // ambient tracks restart seamlessly with no hitch at the loop point.
        alSourcePlay(impl->musicSource);
        if (alGetError() != AL_NO_ERROR) {
            std::fprintf(stderr, "Audio: could not restart background music.\n");
            impl->musicAvailable = false;
        }
    }
}

void Audio::setVolume(float volume) {
    impl->volume = std::clamp(volume, 0.f, 1.f);
    if (!impl->ready) return;
    alListenerf(AL_GAIN, impl->enabled ? impl->volume : 0.f);
    if (alGetError() != AL_NO_ERROR)
        std::fprintf(stderr, "Audio: OpenAL could not set the master volume.\n");
}

float Audio::volume() const {
    return impl->volume;
}

void Audio::setEnabled(bool enabled) {
    impl->enabled = enabled;
    if (!impl->ready) return;
    alListenerf(AL_GAIN, impl->enabled ? impl->volume : 0.f);
    if (alGetError() != AL_NO_ERROR)
        std::fprintf(stderr, "Audio: OpenAL could not change sound output.\n");
}

bool Audio::enabled() const {
    return impl->enabled;
}
