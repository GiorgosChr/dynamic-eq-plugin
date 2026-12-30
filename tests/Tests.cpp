#include "TestKit.h"
#include "Processor.h"
using namespace pc;

std::unique_ptr<PluginBase> createPlugin() { return std::make_unique<DynamicEqProcessor>(); }
std::vector<tk::Settings> transparentSettings() { return { {} }; }
sig::Stereo showcaseSignal (double sr, double s) { return sig::mix (sr, s, 0.7); }

static tk::Settings band (int n, float type, double f, double gain, double q, double range, double thr, double ratio = 4, double attack = 10, double release = 120)
{
    const juce::String s (n);
    return { { "type" + s, type }, { "freq" + s, (float) f }, { "gain" + s, (float) gain }, { "q" + s, (float) q }, { "range" + s, (float) range }, { "thr" + s, (float) thr },
             { "ratio" + s, (float) ratio }, { "attack" + s, (float) attack }, { "release" + s, (float) release }, { "on" + s, 1.f } };
}

void showcase (PluginBase& p)
{
    tk::set (p, band (1, 1, 70, 2, 0.71, -8, -26));
    tk::set (p, band (2, 0, 260, 0, 1.2, -9, -36));
    tk::set (p, band (3, 0, 2800, 1.5, 1.0, 7, -46));
    tk::set (p, band (4, 2, 8200, 3, 0.71, -8, -44));
}

static double gainAt (DynamicEqProcessor& p, double f, double levelDb, double sr = 48000)
{
    const auto n = (int) (sr * 2.5);
    const auto out = tk::render (p, tk::both (sig::sine (f, dbToGain (levelDb), sr, n)), sr).out;
    return gainToDb (std::abs (sig::tone (out.l, f, sr, (int) (sr * 2), (int) (sr * 0.4))) / dbToGain (levelDb));
}

TEST ("Dynamic gain follows the static curve")
{
    // tone on the band centre: detector sees its full level; knee 6 dB
    for (auto f : { 60.0, 250.0, 1000.0, 5000.0, 12000.0 })
        for (auto [level, want] : std::initializer_list<std::pair<double, double>> { { -50, 0 }, { -20, -7.5 }, { -5, -12 } })
        {
            DynamicEqProcessor p;
            tk::set (p, band (1, 0, f, 0, 1, -12, -30, 4, 1, 400));
            tk::near (juce::String (f, 0) + " Hz bell, threshold -30, 4:1, range -12: gain at " + juce::String (level, 0) + " dBFS", gainAt (p, f, level), want, 0.25, "dB");
        }
    DynamicEqProcessor p;
    tk::set (p, band (1, 0, 1000, 0, 1, 9, -30, 20, 1, 400));
    tk::near ("Positive range expands upward: gain at -10 dBFS", gainAt (p, 1000, -10), 9, 0.1, "dB");
}

TEST ("Shelves react to their own region only")
{
    for (auto sr : { 44100.0, 96000.0 })
    {
        DynamicEqProcessor p;
        tk::set (p, band (1, 2, 5000, 0, 0.71, -12, -40, 10, 1, 400));
        const juce::String tag = juce::String (sr / 1000, 1) + " kHz, high shelf 5 kHz: ";
        tk::near (tag + "loud 300 Hz tone", gainAt (p, 300, -6, sr), 0, 0.1, "dB");
        tk::near (tag + "loud 14 kHz tone", gainAt (p, 14000, -6, sr), -12, 0.3, "dB");
    }
}

TEST ("Static bands match the plain equalizer")
{
    for (auto f : { 100.0, 1000.0, 9000.0 })
    {
        DynamicEqProcessor p;
        tk::set (p, band (1, 0, 1000, 8, 1.5, 0, 0));
        const auto want = FilterDesign::make ({ FilterType::bell, 1000, 8, 1.5, 2 }, 48000).response (2 * pi * f / 48000);
        const auto got = tk::response (p, f, 48000);
        tk::below (juce::String (f, 0) + " Hz: magnitude error", std::abs (gainToDb (std::abs (got) / std::abs (want))), 0.01, "dB");
    }
}

TEST ("Below threshold nothing changes")
{
    DynamicEqProcessor p;
    for (int i = 1; i <= 12; ++i) tk::set (p, band (i, (float) (i % 3), 60 * std::exp2 (i * 0.6), 0, 1, -12, 0));
    const auto in = sig::mix (48000, 2, 0.05);
    const auto out = tk::render (p, in, 48000).out;
    double d = 0; for (size_t i = 0; i < in.l.size(); ++i) d = std::max (d, std::abs (in.l[i] - out.l[i]));
    tk::below ("12 armed bands: difference to the input", gainToDb (d, -400), -200, "dBFS");
}

TEST ("Ballistics")
{
    for (auto attack : { 5.0, 50.0 })
    {
        DynamicEqProcessor p;
        tk::set (p, band (1, 0, 2000, 0, 0.5, -24, -40, 20, attack, 100));
        const auto n = 96000;
        auto x = sig::sine (2000, 0.5, 48000, n);
        for (int i = 0; i < n / 2; ++i) x[(size_t) i] *= 0.005;
        const auto out = tk::render (p, tk::both (x), 48000).out.l;
        // envelope from one-cycle peaks
        auto env = [&] (int i) { double m = 0; for (int k = 0; k < 24; ++k) m = std::max (m, std::abs (out[(size_t) (i + k)])); return gainToDb (m / 0.5); };
        const auto end = env (n - 1000);
        int i = n / 2; while (env (i) > end * 0.632) ++i;
        tk::near ("Attack " + juce::String (attack, 0) + " ms: time to 63 % of the reduction", (i - n / 2) / 48.0, attack, attack * 0.12 + 1.0, "ms");
    }
}

TEST ("Modulation noise")
{
    constexpr int size = 1 << 15;
    DynamicEqProcessor p;
    tk::set (p, band (1, 0, 100, 0, 1, -12, -40, 4, 10, 200));
    const auto f = sig::onBin (100, 48000, size);
    const auto out = tk::render (p, tk::both (sig::sine (f, 0.5, 48000, size + 96000)), 48000).out;
    const auto k = juce::roundToInt (f * size / 48000);
    tk::below ("100 Hz tone, 12 dB dynamic cut: THD+N", sig::residualDb (sig::spectrum (out.l, 96000, size), { k }), -70, "dB");
    // energy above 5 kHz would reveal zipper noise from the 16-sample control rate
    const auto spec = sig::spectrum (out.l, 96000, size);
    double s = 0; for (size_t i = 5000 * size / 48000; i < spec.size(); ++i) s += spec[i] * spec[i];
    tk::below ("Same, energy above 5 kHz", 10 * std::log10 (s) - gainToDb (spec[(size_t) k]), -100, "dB");
}

TEST ("External sidechain")
{
    DynamicEqProcessor p;
    tk::set (p, band (1, 0, 1000, 0, 1, -12, -40, 20, 1, 200));
    tk::set (p, { { "external", 1.f } });
    const auto quiet = tk::both (sig::sine (1000, 0.01, 48000, 96000)), key = tk::both (sig::sine (1000, 0.5, 48000, 96000));
    const auto out = tk::render (p, quiet, 48000, { 512 }, &key).out;
    tk::near ("Loud key pulls the band down by its range", gainToDb (sig::rms (out.l, 48000) / sig::rms (quiet.l, 48000)), -12, 0.1, "dB");
}

TEST ("CPU: all twelve bands moving")
{
    DynamicEqProcessor p;
    for (int i = 1; i <= 12; ++i) tk::set (p, band (i, 0, 60 * std::exp2 (i * 0.65), 0, 1, -12, -50));
    const auto r = tk::render (p, sig::mix (48000, 4), 48000);
    tk::below ("Stereo, 48 kHz: share of one core", 100 * r.seconds / 4, 12, "%");
}
