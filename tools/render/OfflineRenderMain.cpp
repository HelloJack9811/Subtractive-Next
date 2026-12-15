// 无 GUI 离线渲染工具（架构 10.2）。
// 用例：
//   1. Init 预设 + 单音 C3：输出有限、峰值合理、频谱主频正确。
//   2. 多声部 16 音：无 NaN（软限幅属于 M4，峰值如实报告）。
//   3. 调制路由：LFO→Pitch、EG2→Cutoff、ModWheel→Cutoff 输出与基线不同。
//   4. 确定性：同一输入两次渲染逐字节一致（固定噪声种子）。
// 同时输出 M1–M3 验收平台的试听 demo WAV 与 render_report.json。
//
// 用法：subnext_render [输出目录]（默认 render_out）

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "engine/SynthEngine.h"

namespace {

using namespace subnext::engine;
namespace dsp = subnext::dsp;

constexpr double kFs = 48000.0;

float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// ---------------------------------------------------------------------------
// WAV（16-bit PCM 单声道）写出。
// ---------------------------------------------------------------------------
void writeWav(const std::string& path, const std::vector<float>& samples, double sampleRate)
{
    std::ofstream f(path, std::ios::binary);
    const std::uint32_t numSamples = static_cast<std::uint32_t>(samples.size());
    const std::uint32_t dataBytes = numSamples * 2;
    const std::uint32_t riffBytes = 36 + dataBytes;
    const std::uint32_t fmtBytes = 16;
    const std::uint16_t pcm = 1, channels = 1;
    const std::uint32_t rate = static_cast<std::uint32_t>(sampleRate);
    const std::uint16_t bits = 16, blockAlign = static_cast<std::uint16_t>(channels * bits / 8);
    const std::uint32_t byteRate = rate * blockAlign;

    auto u32 = [](std::uint32_t v) { return std::string(reinterpret_cast<const char*>(&v), 4); };
    auto u16 = [](std::uint16_t v) { return std::string(reinterpret_cast<const char*>(&v), 2); };

    f << "RIFF" << u32(riffBytes) << "WAVE"
      << "fmt " << u32(fmtBytes) << u16(pcm) << u16(channels)
      << u32(rate) << u32(byteRate) << u16(blockAlign) << u16(bits)
      << "data" << u32(dataBytes);
    for (float v : samples) {
        const auto s = static_cast<std::int16_t>(clampf(v, -1.0f, 1.0f) * 32767.0f);
        f.write(reinterpret_cast<const char*>(&s), 2);
    }
}

// ---------------------------------------------------------------------------
// 统计：峰值 / RMS / 有限性 / FNV-1a 哈希 / 主频（两级搜索 DFT）。
// ---------------------------------------------------------------------------
struct Stats {
    double peak = 0.0, rms = 0.0;
    bool finite = true;
    std::uint64_t hash = 0;
    double dominantHz = 0.0;
};

std::uint64_t fnv1a(const std::vector<float>& x)
{
    std::uint64_t h = 1469598103934665603ull;
    for (float v : x) {
        std::uint32_t bits;
        std::memcpy(&bits, &v, 4);
        for (int b = 0; b < 4; ++b) {
            h ^= (bits >> (8 * b)) & 0xFFu;
            h *= 1099511628211ull;
        }
    }
    return h;
}

double dominantFreq(const std::vector<float>& x, double fs)
{
    const int n = std::min<int>(static_cast<int>(x.size()), 16384);
    const int offset = (static_cast<int>(x.size()) - n) / 2;
    auto power = [&](double f) {
        const double w = 2.0 * 3.14159265358979 * f / fs;
        double re = 0.0, im = 0.0;
        for (int i = 0; i < n; ++i) {
            re += x[offset + i] * std::cos(w * i);
            im -= x[offset + i] * std::sin(w * i);
        }
        return re * re + im * im;
    };
    double bestF = 0.0, bestMag = -1.0;
    for (double f = 20.0; f <= 5000.0; f += 5.0) {
        const double m = power(f);
        if (m > bestMag) { bestMag = m; bestF = f; }
    }
    for (double f = std::max(20.0, bestF - 5.0); f <= bestF + 5.0; f += 0.1) {
        const double m = power(f);
        if (m > bestMag) { bestMag = m; bestF = f; }
    }
    return bestF;
}

Stats computeStats(const std::vector<float>& x)
{
    Stats s;
    double sumSq = 0.0;
    for (float v : x) {
        if (!std::isfinite(v))
            s.finite = false;
        s.peak = std::max(s.peak, static_cast<double>(std::fabs(v)));
        sumSq += double(v) * v;
    }
    s.rms = std::sqrt(sumSq / std::max<size_t>(1, x.size()));
    s.hash = fnv1a(x);
    if (s.finite && s.rms > 1.0e-4)
        s.dominantHz = dominantFreq(x, kFs);
    return s;
}

// ---------------------------------------------------------------------------
// 渲染辅助。
// ---------------------------------------------------------------------------
std::vector<float> renderSeconds(const EngineParams& p, const std::vector<EngineEvent>& events,
                                 double seconds)
{
    SynthEngine eng;
    eng.prepare(kFs, 512);
    std::vector<float> out(static_cast<int>(seconds * kFs), 0.0f);
    eng.render(p, events.data(), static_cast<int>(events.size()), out.data(),
               static_cast<int>(out.size()));
    return out;
}

EngineEvent noteOn(int pos, int note, float vel)
{
    return EngineEvent{ pos, EngineEvent::Type::NoteOn, note, vel };
}
EngineEvent noteOff(int pos, int note)
{
    return EngineEvent{ pos, EngineEvent::Type::NoteOff, note, 0.0f };
}
EngineEvent cc(int pos, int ccNum, float value01)
{
    return EngineEvent{ pos, EngineEvent::Type::CC, ccNum, value01 };
}
EngineEvent pitchBend(int pos, float value)
{
    return EngineEvent{ pos, EngineEvent::Type::PitchBend, 0, value };
}

int samples(double seconds) { return static_cast<int>(seconds * kFs); }

struct Row {
    std::string name, kind, note;
    Stats stats;
    bool pass = true;
    bool hasFile = true;
};

// 立体声渲染与写出（M4：FX1 / FX2 / Master）。
std::vector<float> renderStereoSeconds(const EngineParams& p,
                                       const std::vector<EngineEvent>& events,
                                       double seconds, std::vector<float>* outR)
{
    SynthEngine eng;
    eng.prepare(kFs, 512);
    const int n = static_cast<int>(seconds * kFs);
    std::vector<float> L(static_cast<size_t>(n), 0.0f), R(static_cast<size_t>(n), 0.0f);
    eng.renderStereo(p, events.data(), static_cast<int>(events.size()),
                     L.data(), R.data(), n);
    if (outR)
        *outR = R;
    return L;
}

void writeWavStereo(const std::string& path, const std::vector<float>& left,
                    const std::vector<float>& right, double sampleRate)
{
    std::ofstream f(path, std::ios::binary);
    const std::uint32_t frames = static_cast<std::uint32_t>(std::min(left.size(), right.size()));
    const std::uint32_t dataBytes = frames * 4;
    const std::uint32_t riffBytes = 36 + dataBytes;
    const std::uint16_t pcm = 1, channels = 2, bits = 16;
    const std::uint32_t rate = static_cast<std::uint32_t>(sampleRate);
    const std::uint16_t blockAlign = static_cast<std::uint16_t>(channels * bits / 8);
    const std::uint32_t byteRate = rate * blockAlign;

    auto u32 = [](std::uint32_t v) { return std::string(reinterpret_cast<const char*>(&v), 4); };
    auto u16 = [](std::uint16_t v) { return std::string(reinterpret_cast<const char*>(&v), 2); };

    f << "RIFF" << u32(riffBytes) << "WAVE"
      << "fmt " << u32(16) << u16(pcm) << u16(channels)
      << u32(rate) << u32(byteRate) << u16(blockAlign) << u16(bits)
      << "data" << u32(dataBytes);
    for (std::uint32_t i = 0; i < frames; ++i) {
        for (const float* ch : { &left[i], &right[i] }) {
            const auto sv = static_cast<std::int16_t>(clampf(*ch, -1.0f, 1.0f) * 32767.0f);
            f.write(reinterpret_cast<const char*>(&sv), 2);
        }
    }
}

int stereoDiffCount(const std::vector<float>& l, const std::vector<float>& r)
{
    int diff = 0;
    const size_t n = std::min(l.size(), r.size());
    for (size_t i = 0; i < n; ++i)
        if (std::fabs(l[i] - r[i]) > 1.0e-4f)
            ++diff;
    return diff;
}

void appendRowJson(std::string& json, const Row& r)
{
    char buf[640];
    std::snprintf(buf, sizeof(buf),
                  "\n  { \"name\": \"%s\", \"kind\": \"%s\", "
                  "\"peak\": %.4f, \"rms\": %.4f, \"finite\": %s, "
                  "\"dominantHz\": %.2f, \"hash\": \"%016llx\", \"pass\": %s, \"note\": \"%s\" },",
                  r.name.c_str(), r.kind.c_str(), r.stats.peak, r.stats.rms,
                  r.stats.finite ? "true" : "false", r.stats.dominantHz,
                  (unsigned long long) r.stats.hash, r.pass ? "true" : "false", r.note.c_str());
    json += buf;
}

} // namespace

int main(int argc, char** argv)
{
    const std::string outDir = (argc > 1) ? argv[1] : "render_out";
    juce::File(outDir).createDirectory();

    std::vector<Row> rows;
    auto renderAndWrite = [&](const char* name, const char* kind, const char* note,
                              const EngineParams& p, const std::vector<EngineEvent>& events,
                              double seconds) -> Stats& {
        Row row;
        row.name = name;
        row.kind = kind;
        row.note = note;
        const auto samplesOut = renderSeconds(p, events, seconds);
        row.stats = computeStats(samplesOut);
        writeWav(outDir + "/" + name + ".wav", samplesOut, kFs);
        rows.push_back(std::move(row));
        return rows.back().stats;
    };

    // ---- 用例 1：Init + 单音 C3（M1） ----
    {
        Stats& st = renderAndWrite("case1_init_c3", "case", "finite; peak in (0.02, 1.0); dominant ~130.81 Hz",
                                   EngineParams::makeInit(), { noteOn(0, 48, 0.8f) }, 2.5);
        st.dominantHz = st.dominantHz; // 已计算
        rows.back().pass = st.finite && st.peak > 0.02 && st.peak < 1.0
                           && std::fabs(st.dominantHz - 130.813) < 1.0;
    }

    // ---- 用例 2：16 声部（M1/M2） ----
    {
        std::vector<EngineEvent> ev;
        const int notes[16] = { 48, 55, 60, 64, 67, 72, 76, 79, 48, 55, 60, 64, 67, 72, 76, 79 };
        for (int i = 0; i < 16; ++i)
            ev.push_back(noteOn(samples(0.03 * i), notes[i], 0.8f));
        ev.push_back(noteOff(samples(2.7), 48));
        Stats& st = renderAndWrite("case2_chord16", "case", "finite, no NaN; peak reported (limiter arrives in M4)",
                                   EngineParams::makeInit(), ev, 3.0);
        rows.back().pass = st.finite;
    }

    // ---- 用例 3：调制路由（M3）----
    EngineParams vib = EngineParams::makeInit();
    vib.routing[static_cast<int>(ModSource::Lfo1)] = { ModDestination::GlobalPitch, 0.5f / 48.0f };
    const Stats stVib = renderAndWrite("case3a_lfo_vibrato", "case", "output differs from baseline",
                                       vib, { noteOn(0, 48, 0.8f) }, 2.5);

    EngineParams pluck = EngineParams::makeInit();
    pluck.routing[static_cast<int>(ModSource::Eg2)] = { ModDestination::LpfCutoff, 3.0f / 8.0f };
    const Stats stPluck = renderAndWrite("case3b_eg2_pluck", "case", "output differs from baseline",
                                         pluck, { noteOn(0, 48, 0.8f) }, 2.5);

    std::vector<EngineEvent> ramp;
    ramp.push_back(noteOn(0, 48, 0.8f));
    for (int i = 0; i <= 96; ++i)
        ramp.push_back(cc(samples(2.0 * i / 96.0), 1, i / 96.0f));
    EngineParams mw = EngineParams::makeInit();
    mw.routing[static_cast<int>(ModSource::ModWheel)] = { ModDestination::LpfCutoff, 3.0f / 8.0f };
    const Stats stMw = renderAndWrite("case3c_modwheel_cutoff", "case", "output differs from baseline",
                                      mw, ramp, 2.5);

    // ---- 用例 4：确定性 ----
    const Stats stAgain = computeStats(renderSeconds(EngineParams::makeInit(),
                                                     { noteOn(0, 48, 0.8f) }, 2.5));

    // 派生判据行（无 WAV 文件）。
    const Stats& baseline = rows.front().stats;
    rows.push_back(Row{ "case3_mod_routes_differ", "case",
                        "3 route hashes all differ from baseline", stVib,
                        stVib.hash != baseline.hash && stPluck.hash != baseline.hash
                            && stMw.hash != baseline.hash,
                        false });
    rows.push_back(Row{ "case4_determinism", "case",
                        "second render of case1 is byte-identical", stAgain,
                        stAgain.hash == baseline.hash, false });

    // ---- M1 试听 demo ----
    {
        EngineParams p = EngineParams::makeInit();
        p.osc1.wave = dsp::OscWaveform::Sine;
        renderAndWrite("demo_m1_02_sine_c3", "demo", "OSC1 Sine, C3, 1.5s", p, { noteOn(0, 48, 0.8f) }, 1.5);
        p.osc1.wave = dsp::OscWaveform::Triangle;
        renderAndWrite("demo_m1_03_triangle_c3", "demo", "OSC1 Triangle, C3, 1.5s", p, { noteOn(0, 48, 0.8f) }, 1.5);
        p.osc1.wave = dsp::OscWaveform::Pulse25;
        renderAndWrite("demo_m1_04_pulse25_c3", "demo", "OSC1 25% Pulse, C3, 1.5s", p, { noteOn(0, 48, 0.8f) }, 1.5);

        EngineParams nw = EngineParams::makeInit();
        nw.osc1.level = 0.0f;
        nw.noise.level = 0.6f;
        renderAndWrite("demo_m1_05_noise_white", "demo", "Noise White 60%, 2s", nw, { noteOn(0, 48, 0.8f) }, 2.0);
        EngineParams np = nw;
        np.noise.type = dsp::NoiseType::Pink;
        renderAndWrite("demo_m1_06_noise_pink", "demo", "Noise Pink 60%, 2s", np, { noteOn(0, 48, 0.8f) }, 2.0);
    }

    // ---- M2 试听 demo ----
    {
        EngineParams p = EngineParams::makeInit();
        p.lpf.cutoffHz = 500.0f;
        p.lpf.resonance = 0.9f;
        renderAndWrite("demo_m2_07_filter_res", "demo", "LPF 500Hz Res90%, saw C3, 3s", p, { noteOn(0, 48, 0.8f) }, 3.0);

        EngineParams so = EngineParams::makeInit();
        so.lpf.cutoffHz = 440.0f;
        so.lpf.resonance = 1.0f;
        renderAndWrite("demo_m2_08_selfosc", "demo", "LPF Res100% self-osc near A4 (note gated), 2.5s", so, { noteOn(0, 48, 0.3f) }, 2.5);

        EngineParams kt = EngineParams::makeInit();
        kt.lpf.cutoffHz = 1100.0f;
        kt.lpf.keytrack = 1.0f;
        std::vector<EngineEvent> arp;
        const int arpNotes[8] = { 36, 43, 48, 52, 55, 60, 64, 67 };
        for (int i = 0; i < 8; ++i) {
            arp.push_back(noteOn(samples(0.32 * i), arpNotes[i], 0.8f));
            arp.push_back(noteOff(samples(0.32 * i + 0.28), arpNotes[i]));
        }
        renderAndWrite("demo_m2_09_keytrack_arp", "demo", "LPF Keytrack100%: brightness rises with pitch, 3s", kt, arp, 3.0);

        EngineParams mono = EngineParams::makeInit();
        mono.voiceMode = VoiceMode::Mono;
        std::vector<EngineEvent> phrase;
        const int ph[5] = { 48, 52, 55, 52, 48 };
        for (int i = 0; i < 5; ++i) {
            phrase.push_back(noteOn(samples(0.5 * i), ph[i], 0.8f));
            phrase.push_back(noteOff(samples(0.5 * i + 0.42), ph[i]));
        }
        renderAndWrite("demo_m2_10_mono_phrase", "demo", "Mono: last-note priority, retriggered attacks, 3s", mono, phrase, 3.0);

        EngineParams leg = mono;
        leg.voiceMode = VoiceMode::Legato;
        renderAndWrite("demo_m2_11_legato_phrase", "demo", "Legato: pitch changes without retrigger, 3s", leg, phrase, 3.0);

        EngineParams pb = EngineParams::makeInit();
        std::vector<EngineEvent> bend;
        bend.push_back(noteOn(0, 48, 0.8f));
        for (int i = 0; i <= 96; ++i)
            bend.push_back(pitchBend(samples(0.5 + 2.0 * i / 96.0), std::sin(3.14159265f * i / 96.0f)));
        renderAndWrite("demo_m2_12_pitchbend", "demo", "Pitch bend ±2 st hardwired to Global Pitch, 3s", pb, bend, 3.0);
    }

    // ---- M3 试听 demo ----
    renderAndWrite("demo_m3_13_vibrato", "demo", "LFO1 5Hz -> GlobalPitch ±0.5 st, 2.5s", vib, { noteOn(0, 48, 0.8f) }, 2.5);
    renderAndWrite("demo_m3_14_eg2_pluck", "demo", "EG2 -> LPF Cutoff +3 oct (decay 300ms), 2.5s", pluck, { noteOn(0, 48, 0.8f) }, 2.5);
    renderAndWrite("demo_m3_15_modwheel_cutoff", "demo", "ModWheel -> LPF Cutoff +3 oct, 2.5s ramp", mw, ramp, 2.5);

    {
        EngineParams tr = EngineParams::makeInit();
        tr.routing[static_cast<int>(ModSource::Lfo1)] = { ModDestination::AmpLevel, 0.5f };
        tr.lfo1.rateHz = 4.0f;
        renderAndWrite("demo_m3_16_tremolo", "demo", "LFO1 4Hz -> AmpLevel ±50%, 3s", tr, { noteOn(0, 48, 0.8f) }, 3.0);

        EngineParams beat = EngineParams::makeInit();
        beat.routing[static_cast<int>(ModSource::Lfo1)] = { ModDestination::GlobalPitch, 1.0f / 48.0f };
        beat.lfo1.sync = true;
        beat.lfo1.division = dsp::SyncDivision::Quarter;
        beat.bpm = 120.0f;
        renderAndWrite("demo_m3_17_sync_vibrato", "demo", "LFO1 Sync Quarter@120BPM (2Hz) -> Pitch ±1 st, 3s", beat, { noteOn(0, 48, 0.8f) }, 3.0);
    }

    // ---- 用例 4：FX1 四模式 / FX2 Ping-Pong / Master（M4）----
    {
        const int chord[4] = { 48, 55, 60, 64 };
        auto chordEvents = [&](double dur) {
            std::vector<EngineEvent> ev;
            for (int n : chord) {
                ev.push_back(noteOn(0, n, 0.8f));
                ev.push_back(noteOff(samples(dur - 0.4), n));
            }
            return ev;
        };

        const char* modeNames[4] = { "Off", "Chorus", "Ensemble", "Phaser" };
        bool allPass = true;
        double anyPeak = 0;
        for (int m = 0; m < 4; ++m) {
            EngineParams p = EngineParams::makeInit();
            p.fx1.mode = static_cast<Fx1Mode>(m);
            p.fx1.chorus = Fx1Defaults::chorus();
            p.fx1.ensemble = Fx1Defaults::ensemble();
            p.fx1.phaser = Fx1Defaults::phaser();
            const auto ev = chordEvents(2.0);
            std::vector<float> R;
            const auto L = renderStereoSeconds(p, ev, 2.0, &R);
            const auto st = computeStats(L);
            const int diff = stereoDiffCount(L, R);
            allPass = allPass && st.finite
                      && ((m == 0) ? (diff == 0) : (diff > 1000));
            anyPeak = std::max(anyPeak, st.peak);
            rows.push_back(Row{ std::string("case4_fx1_") + modeNames[m], "case",
                                m == 0 ? "L==R exact" : "stereo difference present",
                                st, st.finite && ((m == 0) ? (diff == 0) : (diff > 1000)),
                                false });
        }
        rows.push_back(Row{ "case4_fx1_modes", "case",
                            "four modes finite; Off passes mono; modulated modes are stereo",
                            Stats{ anyPeak, 0, true, 0, 0 }, allPass, false });

        // FX2 Ping-Pong（Tempo Sync Eighth @120 = 250 ms）。
        EngineParams pp = EngineParams::makeInit();
        pp.fx2.sync = true;
        pp.fx2.division = dsp::SyncDivision::Eighth;
        pp.fx2.feedback = 0.45f;
        pp.fx2.mix = 0.5f;
        pp.fx2.pingpong = true;
        const auto ev = chordEvents(2.5);
        std::vector<float> Rpp;
        const auto Lpp = renderStereoSeconds(pp, ev, 2.5, &Rpp);
        const auto stPp = computeStats(Lpp);
        const int diffPp = stereoDiffCount(Lpp, Rpp);
        rows.push_back(Row{ "case4_fx2_pingpong", "case",
                            "finite; stereo alternation present; peak <= 1.0",
                            stPp, stPp.finite && diffPp > 1000 && stPp.peak <= 1.0, false });

        // Master 限幅：16 声部 + 12 dB，输出有界。
        EngineParams loud = EngineParams::makeInit();
        loud.masterVolumeDb = 12.0f;
        std::vector<EngineEvent> ev16;
        const int notes16[16] = { 48, 55, 60, 64, 67, 72, 76, 79, 48, 55, 60, 64, 67, 72, 76, 79 };
        for (int n : notes16)
            ev16.push_back(noteOn(0, n, 0.8f));
        const auto Ll = renderStereoSeconds(loud, ev16, 2.0, nullptr);
        const auto stL = computeStats(Ll);
        rows.push_back(Row{ "case4_master_limit", "case",
                            "16 voices +12 dB bounded by soft limiter",
                            stL, stL.finite && stL.peak <= 1.0, false });

        // 立体声链确定性：同参数两次渲染逐字节一致。
        std::vector<float> R2;
        const auto L2 = renderStereoSeconds(pp, ev, 2.5, &R2);
        const auto st2 = computeStats(L2);
        rows.push_back(Row{ "case4_determinism_stereo", "case",
                            "two stereo renders byte-identical",
                            st2, st2.hash == stPp.hash, false });

        // ---- M4 试听 demo ----
        auto writeStereoDemo = [&](const char* name, const char* note, EngineParams p,
                                   const std::vector<EngineEvent>& ev, double seconds) {
            std::vector<float> R;
            const auto L = renderStereoSeconds(p, ev, seconds, &R);
            writeWavStereo(outDir + "/" + name + ".wav", L, R, kFs);
            const auto st = computeStats(L);
            rows.push_back(Row{ name, "demo", note, st, true, true });
        };

        EngineParams ch = EngineParams::makeInit();
        ch.fx1.mode = Fx1Mode::Chorus;
        ch.fx1.chorus = Fx1Defaults::chorus();
        writeStereoDemo("demo_m4_18_chorus", "FX1 Chorus (0.6Hz / 50% / 50%), saw chord, 2s",
                        ch, chordEvents(2.0), 2.0);

        EngineParams en = EngineParams::makeInit();
        en.fx1.mode = Fx1Mode::Ensemble;
        en.fx1.ensemble = Fx1Defaults::ensemble();
        writeStereoDemo("demo_m4_19_ensemble", "FX1 Ensemble (0.7Hz / 60% / 50%), saw chord, 2s",
                        en, chordEvents(2.0), 2.0);

        EngineParams ph = EngineParams::makeInit();
        ph.fx1.mode = Fx1Mode::Phaser;
        ph.fx1.phaser = Fx1Defaults::phaser();
        writeStereoDemo("demo_m4_20_phaser", "FX1 Phaser (0.4Hz / 70% / 800Hz / 35% / 50%), 2s",
                        ph, chordEvents(2.0), 2.0);

        EngineParams dly = EngineParams::makeInit();
        dly.fx2.sync = true;
        dly.fx2.division = dsp::SyncDivision::Eighth;
        dly.fx2.feedback = 0.45f;
        dly.fx2.mix = 0.35f;
        dly.fx2.pingpong = true;
        writeStereoDemo("demo_m4_21_delay_pingpong",
                        "FX2 Ping-Pong, Eighth @120BPM (250ms), mix 35%, 2.5s",
                        dly, chordEvents(2.5), 2.5);

        EngineParams dly2 = EngineParams::makeInit();
        dly2.fx2.timeMsL = 350.0f;
        dly2.fx2.timeMsR = 700.0f;
        dly2.fx2.link = false;
        dly2.fx2.feedback = 0.4f;
        dly2.fx2.mix = 0.35f;
        writeStereoDemo("demo_m4_22_delay_free", "FX2 free time 350/700ms (Link off), mix 35%, 2.5s",
                        dly2, chordEvents(2.5), 2.5);

        writeStereoDemo("demo_m4_23_master_stress", "16 voices, master +12 dB -> soft limiter, 2s",
                        loud, ev16, 2.0);
    }

    // ---- 输出 render_report.json ----
    std::string report = "{\n \"sampleRate\": 48000,\n \"format\": \"wav/16bit/mono\",\n \"cases\": [";
    for (size_t i = 0; i < rows.size(); ++i) {
        appendRowJson(report, rows[i]);
        if (i + 1 == rows.size())
            report.pop_back(); // 去掉最后一个逗号
    }
    report += "\n ]\n}\n";
    {
        std::ofstream f(outDir + "/render_report.json");
        f << report;
    }

    int failed = 0;
    for (const auto& r : rows)
        if (r.kind == "case" && !r.pass)
            ++failed;

    std::printf("render: %zu clips -> %s\n", rows.size(), outDir.c_str());
    for (const auto& r : rows)
        std::printf("  %-26s peak=%7.4f rms=%7.4f dom=%8.2fHz %s%s\n", r.name.c_str(),
                    r.stats.peak, r.stats.rms, r.stats.dominantHz,
                    r.stats.finite ? "finite" : "NON-FINITE",
                    (r.kind == "case" && !r.pass) ? "  [FAIL]" : "");
    std::printf("cases failed: %d\n", failed);
    return failed == 0 ? 0 : 1;
}
