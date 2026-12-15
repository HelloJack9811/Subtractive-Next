// 效果与输出测试（架构 10.1 EffectsTests + 10.2 用例 4）：
// FX1 四模式输出有限、Off 直通、模式切换参数重置默认值（H1）；
// Chorus / Ensemble 调制延迟与立体声差异；Phaser 全通与反馈有界；
// Delay 左右时间、Link、Ping-Pong 交替、Feedback 封顶、Tone 低通、Tempo Sync 换算；
// MasterStage 音量与软限幅；SynthEngine 立体声链冒烟。

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "engine/Fx1Processor.h"
#include "engine/Fx2Processor.h"
#include "engine/MasterStage.h"
#include "engine/SynthEngine.h"

namespace {

using namespace subnext::engine;
using subnext::dsp::SyncDivision;

class EffectsTests : public juce::UnitTest
{
public:
    EffectsTests() : juce::UnitTest("EffectsTests") {}

    void runTest() override
    {
        testMasterStage();
        testFx1Defaults();
        testFx1OffPassthrough();
        testFx1ModeSwitchReset();
        testChorus();
        testEnsemble();
        testPhaser();
        testDelayNormal();
        testDelayFeedbackAndTone();
        testPingPong();
        testFx2LinkAndSync();
        testSynthEngineStereo();
    }

private:
    static std::vector<float> sine(double fs, double freq, int n, float amp)
    {
        std::vector<float> x(n);
        for (int i = 0; i < n; ++i)
            x[i] = static_cast<float>(amp * std::sin(2.0 * 3.14159265358979 * freq * i / fs));
        return x;
    }

    static double rms(const std::vector<float>& x)
    {
        double s = 0;
        for (float v : x)
            s += v * v;
        return std::sqrt(s / std::max<size_t>(1, x.size()));
    }

    void testMasterStage()
    {
        beginTest("master stage: volume smoothing and soft limiter");

        MasterStage m;
        m.prepare(48000.0);

        // 0 dB：正弦直通（膝点以下）。
        m.setTargetDb(0.0f);
        auto in = sine(48000.0, 220.0, 4800, 0.5f);
        double err = 0;
        for (int i = 0; i < 4800; ++i) {
            float l = in[i], r = in[i];
            m.processSample(l, r);
            expect(std::isfinite(l));
            if (i > 960) // 等增益平滑收敛
                err = std::max(err, static_cast<double>(std::fabs(l - in[i])));
        }
        expect(err < 0.02);

        // −60 dB：静音（跳过前 8000 采样的增益平滑段）。
        m.setTargetDb(-60.0f);
        float peak = 0;
        for (int i = 0; i < 48000; ++i) {
            float l = in[i % 4800], r = 0.0f;
            m.processSample(l, r);
            if (i > 8000)
                peak = std::max(peak, std::fabs(l));
        }
        expect(peak < 0.01f);

        // +12 dB 满幅正弦：软限幅有界。
        m.setTargetDb(12.0f);
        peak = 0;
        for (int i = 0; i < 96000; ++i) {
            float l = in[i % 4800] * 2.0f, r = l;
            m.processSample(l, r);
            expect(std::isfinite(l));
            peak = std::max(peak, std::fabs(l));
        }
        expect(peak <= 1.0f);
    }

    void testFx1Defaults()
    {
        beginTest("fx1 defaults match ui-controls");

        const auto c = Fx1Defaults::chorus();
        expect(std::fabs(c.rate - 0.6f) < 1.0e-6f && c.depth == 0.5f && c.mix == 0.5f);
        const auto e = Fx1Defaults::ensemble();
        expect(std::fabs(e.rate - 0.7f) < 1.0e-6f && e.depth == 0.6f && e.mix == 0.5f);
        const auto p = Fx1Defaults::phaser();
        expect(std::fabs(p.rate - 0.4f) < 1.0e-6f && p.depth == 0.7f
               && std::fabs(p.centerHz - 800.0f) < 1.0e-4f && p.feedback == 0.35f
               && p.mix == 0.5f);
    }

    void testFx1OffPassthrough()
    {
        beginTest("fx1 off: exact mono duplication");

        Fx1Processor fx1;
        fx1.prepare(48000.0);
        Fx1Params p; // Off
        fx1.updateTargets(p);
        for (int i = 0; i < 32; ++i) {
            const float x = 0.25f * static_cast<float>(i) - 1.0f;
            float l = 0, r = 0;
            fx1.processSample(x, l, r);
            expect(l == x && r == x);
        }
        expect(fx1.mode() == Fx1Mode::Off);
    }

    void testFx1ModeSwitchReset()
    {
        beginTest("fx1 mode switch resets params to defaults (H1)");

        Fx1Processor fx1;
        fx1.prepare(48000.0);

        // 切换当块：即使快照值不是默认值，进入模式的参数也被重置为默认值。
        Fx1Params p;
        p.mode = Fx1Mode::Chorus;
        p.chorus = { 3.0f, 1.0f, 1.0f };
        fx1.updateTargets(p);
        expect(fx1.mode() == Fx1Mode::Chorus);
        const auto applied = fx1.appliedChorus();
        expect(applied.rate == Fx1Defaults::chorus().rate
               && applied.depth == Fx1Defaults::chorus().depth
               && applied.mix == Fx1Defaults::chorus().mix);

        // 同模式下一块：跟随快照值。
        fx1.updateTargets(p);
        const auto applied2 = fx1.appliedChorus();
        expect(applied2.rate == 3.0f && applied2.depth == 1.0f && applied2.mix == 1.0f);

        // 切到 Phaser：Phaser 参数重置且状态清零（旧模式尾音不再读取）。
        p.mode = Fx1Mode::Phaser;
        p.phaser = { 8.0f, 0.1f, 4000.0f, 0.9f, 1.0f };
        fx1.updateTargets(p);
        expect(fx1.appliedPhaser().rate == Fx1Defaults::phaser().rate
               && fx1.appliedPhaser().centerHz == Fx1Defaults::phaser().centerHz);
    }

    void testChorus()
    {
        beginTest("chorus: zero-depth delay copy and stereo spread");

        subnext::dsp::Chorus ch;
        ch.prepare(48000.0);

        // Depth 0、Mix 1：输出 = 12 ms 延迟副本（576 采样），L == R。
        auto in = sine(48000.0, 220.0, 9600, 0.5f);
        const int d = 576;
        double err = 0;
        int stereoDiff = 0;
        for (int i = 0; i < 9600; ++i) {
            float l = 0, r = 0;
            ch.process(in[i], 0.6f, 0.0f, 1.0f, l, r);
            if (l != r)
                ++stereoDiff;
            if (i >= d + 480) // 等首段充满
                err = std::max(err, static_cast<double>(std::fabs(l - in[i - d])));
        }
        expect(stereoDiff == 0);
        expect(err < 0.05);

        // Depth > 0：L / R 反相调制，应有立体声差异且有限。
        ch.clear();
        stereoDiff = 0;
        for (int i = 0; i < 9600; ++i) {
            float l = 0, r = 0;
            ch.process(in[i], 1.0f, 1.0f, 0.5f, l, r);
            expect(std::isfinite(l) && std::isfinite(r));
            if (std::fabs(l - r) > 1.0e-4f)
                ++stereoDiff;
        }
        expect(stereoDiff > 100);
    }

    void testEnsemble()
    {
        beginTest("ensemble: three lines, stereo difference, finite");

        subnext::dsp::Ensemble en;
        en.prepare(48000.0);
        auto in = sine(48000.0, 220.0, 9600, 0.5f);
        int stereoDiff = 0;
        for (int i = 0; i < 9600; ++i) {
            float l = 0, r = 0;
            en.process(in[i], 0.7f, 0.6f, 1.0f, l, r);
            expect(std::isfinite(l) && std::isfinite(r));
            if (std::fabs(l - r) > 1.0e-4f)
                ++stereoDiff;
        }
        expect(stereoDiff > 100);
    }

    void testPhaser()
    {
        beginTest("phaser: unity allpass, stereo width, bounded feedback");

        subnext::dsp::Phaser ph;
        ph.prepare(48000.0);

        // Depth 0、Feedback 0、Mix 1：全通增益为 1（RMS 守恒）。
        auto in = sine(48000.0, 400.0, 9600, 0.5f);
        std::vector<float> out(9600);
        for (int i = 0; i < 9600; ++i) {
            float l = 0, r = 0;
            ph.process(in[i], 0.4f, 0.0f, 1000.0f, 0.0f, 1.0f, l, r);
            out[i] = l;
        }
        expect(std::fabs(rms(out) / rms(in) - 1.0) < 0.05);

        // Depth > 0：L / R 90° 相位差产生宽度。
        ph.clear();
        int stereoDiff = 0;
        for (int i = 0; i < 9600; ++i) {
            float l = 0, r = 0;
            ph.process(in[i], 0.4f, 0.7f, 800.0f, 0.0f, 1.0f, l, r);
            if (std::fabs(l - r) > 1.0e-4f)
                ++stereoDiff;
            expect(std::isfinite(l) && std::isfinite(r));
        }
        expect(stereoDiff > 100);

        // Feedback 90%：闭环有界。
        ph.clear();
        float peak = 0;
        for (int i = 0; i < 96000; ++i) {
            float l = 0, r = 0;
            ph.process(in[i % 9600], 0.4f, 0.7f, 800.0f, 0.9f, 1.0f, l, r);
            peak = std::max(peak, std::fabs(l));
            expect(std::isfinite(l));
        }
        expect(peak < 2.0f);
    }

    void testDelayNormal()
    {
        beginTest("delay: L/R times, impulse placement");

        // 左输入冲激：0.1 s 后出现在 wetL；正常模式右线不接收左输入。
        subnext::dsp::DelayFx fx;
        fx.prepare(48000.0);
        std::vector<float> wetL(24000, 0.0f), wetR(24000, 0.0f);
        for (int i = 0; i < 24000; ++i) {
            const float inL = (i == 0) ? 1.0f : 0.0f;
            fx.process(inL, 0.0f, 0.1f, 0.2f, 0.0f, 20000.0f, false, wetL[i], wetR[i]);
        }
        int argL = 0;
        float maxR = 0;
        for (int i = 1; i < 24000; ++i) {
            if (std::fabs(wetL[i]) > std::fabs(wetL[argL]))
                argL = i;
            maxR = std::max(maxR, std::fabs(wetR[i]));
        }
        expect(std::abs(argL - 4800) <= 8);
        expect(maxR == 0.0f); // 无反馈时右线无信号

        // 右输入冲激：0.2 s 后出现在 wetR。
        subnext::dsp::DelayFx fx2;
        fx2.prepare(48000.0);
        std::vector<float> wetR2(24000, 0.0f);
        for (int i = 0; i < 24000; ++i) {
            const float inR = (i == 0) ? 1.0f : 0.0f;
            float wl = 0, wr = 0;
            fx2.process(0.0f, inR, 0.1f, 0.2f, 0.0f, 20000.0f, false, wl, wr);
            wetR2[i] = wr;
        }
        int argR = 0;
        for (int i = 1; i < 24000; ++i)
            if (std::fabs(wetR2[i]) > std::fabs(wetR2[argR]))
                argR = i;
        expect(std::abs(argR - 9600) <= 8);
    }

    void testDelayFeedbackAndTone()
    {
        beginTest("delay: feedback cap 95% decays, tone lowpass attenuates repeats");

        // 每个回声间隔 50 ms（2400 采样）；按窗取峰值，断言逐窗衰减。
        subnext::dsp::DelayFx fx;
        fx.prepare(48000.0);
        constexpr int kEcho = 2400;
        std::vector<float> windowPeak(48000 / kEcho, 0.0f);
        for (int i = 0; i < 48000; ++i) {
            const float in = (i == 0) ? 1.0f : 0.0f;
            float wl = 0, wr = 0;
            fx.process(in, 0.0f, 0.05f, 0.05f, 0.95f, 20000.0f, false, wl, wr);
            windowPeak[i / kEcho] = std::max(windowPeak[i / kEcho], std::fabs(wl));
        }
        int sounding = 0;
        for (size_t w = 1; w < windowPeak.size(); ++w) {
            if (windowPeak[w] > 0.01f)
                ++sounding;
            if (w + 1 < windowPeak.size())
                expect(windowPeak[w + 1] <= windowPeak[w] + 0.02f); // 逐回声衰减（容差含尾音混合）
        }
        expect(sounding > 10); // 0.95 反馈在 2 秒内持续回声

        // Tone 200 Hz：fb=0.9 时第二声回声（约 0.9·tone(1)）被强衰减。
        auto secondEchoPeak = [&](float toneHz) {
            subnext::dsp::DelayFx f;
            f.prepare(48000.0);
            float peak = 0;
            for (int i = 0; i < 7200; ++i) {
                const float in = (i == 0) ? 1.0f : 0.0f;
                float wl = 0, wr = 0;
                f.process(in, 0.0f, 0.05f, 0.05f, 0.9f, toneHz, false, wl, wr);
                if (i >= 4800) // 第二声回声窗口（第一声在 2400）
                    peak = std::max(peak, std::fabs(wl));
            }
            return peak;
        };
        const float dark = secondEchoPeak(200.0f);
        const float bright = secondEchoPeak(20000.0f);
        logMessage(juce::String::formatted("tone echoes: dark=%g bright=%g", dark, bright));
        expect(dark < 0.5f);
        expect(bright > dark);
    }

    void testPingPong()
    {
        beginTest("ping-pong: echoes alternate L -> R");

        subnext::dsp::DelayFx fx;
        fx.prepare(48000.0);
        std::vector<float> wetL(24000, 0.0f), wetR(24000, 0.0f);
        for (int i = 0; i < 24000; ++i) {
            const float in = (i == 0) ? 1.0f : 0.0f;
            fx.process(in, in, 0.1f, 0.1f, 0.9f, 20000.0f, true, wetL[i], wetR[i]);
        }
        int argL = 0, argR = 0;
        for (int i = 1; i < 24000; ++i) {
            if (std::fabs(wetL[i]) > std::fabs(wetL[argL]))
                argL = i;
            if (std::fabs(wetR[i]) > std::fabs(wetR[argR]))
                argR = i;
        }
        // 第一声回声在 L（0.1 s），第二声弹到 R（约 0.2 s）。
        expect(std::abs(argL - 4800) <= 16);
        expect(argR > argL + 2400);
    }

    void testFx2LinkAndSync()
    {
        beginTest("fx2: link follows L; tempo sync divisions and clamps");

        Fx2Processor fx2;
        fx2.prepare(48000.0);

        Fx2Params p;
        p.timeMsL = 350.0f;
        p.timeMsR = 700.0f;
        p.link = true;
        fx2.updateTargets(p, 120.0f);
        expect(std::fabs(fx2.targetSecL() - 0.35f) < 1.0e-6f);
        expect(std::fabs(fx2.targetSecR() - 0.35f) < 1.0e-6f); // Link：R 跟随 L

        p.link = false;
        fx2.updateTargets(p, 120.0f);
        expect(std::fabs(fx2.targetSecR() - 0.70f) < 1.0e-6f);

        // Tempo Sync：分档换算与 4 s 上限钳制。
        expect(std::fabs(Fx2Processor::syncedDelaySeconds(SyncDivision::Quarter, 120.0f) - 0.5f) < 1.0e-5f);
        expect(std::fabs(Fx2Processor::syncedDelaySeconds(SyncDivision::Eighth, 120.0f) - 0.25f) < 1.0e-5f);
        expect(std::fabs(Fx2Processor::syncedDelaySeconds(SyncDivision::ThirtySecond, 240.0f) - 0.03125f) < 1.0e-5f);
        expect(Fx2Processor::syncedDelaySeconds(SyncDivision::Whole, 40.0f) <= 4.0f);

        p.sync = true;
        p.division = SyncDivision::Quarter;
        fx2.updateTargets(p, 120.0f);
        expect(std::fabs(fx2.targetSecL() - 0.5f) < 1.0e-5f);
        expect(std::fabs(fx2.targetSecR() - 0.5f) < 1.0e-5f);
    }

    void testSynthEngineStereo()
    {
        beginTest("synth engine stereo chain: finite, stereo image, bounded");

        SynthEngine eng;
        eng.prepare(48000.0, 512);
        EngineParams p;
        p.fx1.mode = Fx1Mode::Chorus;
        p.fx1.chorus = Fx1Defaults::chorus();
        p.fx2.mix = 0.3f;

        std::vector<EngineEvent> events = { EngineEvent{ 0, EngineEvent::Type::NoteOn, 48, 0.8f } };
        std::vector<float> outL(48000, 0.0f), outR(48000, 0.0f);
        eng.renderStereo(p, events.data(), (int) events.size(), outL.data(), outR.data(), 48000);

        int stereoDiff = 0;
        float peak = 0;
        for (int i = 0; i < 48000; ++i) {
            expect(std::isfinite(outL[i]) && std::isfinite(outR[i]));
            if (std::fabs(outL[i] - outR[i]) > 1.0e-4f)
                ++stereoDiff;
            peak = std::max(peak, std::fabs(outL[i]));
        }
        expect(stereoDiff > 1000); // Chorus 产生立体声差异
        expect(peak <= 1.0f);      // Master 软限幅兜底
    }
};

static EffectsTests effectsTests;

} // namespace
