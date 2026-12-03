// Offline checks for Rubbish's Character models, compiled against the plugin's own code
// (Source/dsp/*Model.cpp, CharacterBank.cpp). Reports, per Character and Push setting:
// stability with extreme input, silence in -> silence out, the quietest a soft note can get
// at full Drive, distortion and 2nd/3rd harmonic vs Drive, aliasing on a high note, how the
// Tube's bias responds to a hit, and processing cost.
// Build (8x, as the plugin): clang++ -std=c++17 -O2 -I../../Source/dsp check.cpp ../../Source/dsp/{Tape,Console,Tube,SineShaper,Diode,Rectifier}Model.cpp ../../Source/dsp/CharacterBank.cpp -o check
#include "CharacterBank.h"

#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <vector>

using namespace rubbish;

static const char* names[] = { "Tape", "Console", "Tube", "Sine Shaper", "Diode", "Rectifier" };
static const double baseRate = 48000.0;
#ifndef OVERSAMPLING
#define OVERSAMPLING 8
#endif
static const int oversampling = OVERSAMPLING;
static const double rate = baseRate * oversampling;

static double dbToGain (double db) { return std::pow (10.0, db / 20.0); }

// ---------- 4x resampling (Kaiser-windowed sinc), standing in for juce::dsp::Oversampling ----------
static const int tapsPerPhase = 48, taps = tapsPerPhase * oversampling;

static std::vector<double> lowpass()
{
    auto i0 = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 40; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
    std::vector<double> h (taps); double sum = 0, mid = (taps - 1) / 2.0;
    for (int i = 0; i < taps; ++i)
    {
        double t = i - mid, r = t / mid, c = 0.45 / oversampling;
        h[i] = (t == 0 ? 2 * c : std::sin (2 * M_PI * c * t) / (M_PI * t)) * i0 (10 * std::sqrt (std::fmax (0.0, 1 - r * r))) / i0 (10);
        sum += h[i];
    }
    for (auto& v : h) v /= sum;
    return h;
}

static std::vector<double> upsample (const std::vector<double>& x, const std::vector<double>& h)
{
    std::vector<double> y (x.size() * oversampling);
    for (size_t n = 0; n < y.size(); ++n)
    {
        double s = 0; int phase = (int) (n % oversampling); long base = (long) (n / oversampling);
        for (int k = 0; k < tapsPerPhase && base - k >= 0; ++k) s += h[phase + k * oversampling] * x[(size_t) (base - k)];
        y[n] = s * oversampling;
    }
    return y;
}

static std::vector<double> downsample (const std::vector<double>& x, const std::vector<double>& h, size_t length)
{
    std::vector<double> y (length);
    for (size_t m = 0; m < length; ++m)
    {
        size_t n = m * oversampling + taps - 1; double s = 0;
        for (int k = 0; k < taps && n >= (size_t) k; ++k) if (n - k < x.size()) s += h[k] * x[n - k];
        y[m] = s;
    }
    return y;
}

// ---------- running a Character like DistortionStage does ----------
static DriveState driveAt (double driveDb, double push) { return { (float) driveDb, (float) (driveDb + 20.0 * push), (float) push }; }

// Signal is at the base rate and already scaled to plugin input level; returns the base-rate output.
static std::vector<double> run (Character c, const std::vector<double>& in, const DriveState& d, const std::vector<double>& h)
{
    std::vector<double> driven (in); for (auto& v : driven) v *= dbToGain (d.totalDb);
    auto up = upsample (driven, h);
    CharacterBank bank; bank.prepare (rate); bank.reset(); bank.setDrive (c, d);
    for (auto& v : up) v = bank.process (c, (float) v);
    auto out = downsample (up, h, in.size());
    double dcIn = 0, dcOut = 0, r = std::exp (-2 * M_PI * 10.0 / baseRate); // 10 Hz DC blocker, as in the plugin
    for (auto& v : out) { double hp = v - dcIn + r * dcOut; dcIn = v; dcOut = hp; v = hp; }
    return out;
}

static std::vector<double> sine (double hz, double peakDb, double seconds)
{
    std::vector<double> x ((size_t) (seconds * baseRate));
    for (size_t i = 0; i < x.size(); ++i) x[i] = dbToGain (peakDb) * std::sin (2 * M_PI * hz * i / baseRate);
    return x;
}

// Amplitude at a frequency via a Blackman-Harris-windowed DFT over [start, start+len).
static double amplitudeAt (const std::vector<double>& x, size_t start, size_t len, double hz)
{
    std::complex<double> acc = 0; double wsum = 0;
    for (size_t i = 0; i < len; ++i)
    {
        double a = 2 * M_PI * i / (len - 1);
        double w = 0.35875 - 0.48829 * std::cos (a) + 0.14128 * std::cos (2 * a) - 0.01168 * std::cos (3 * a);
        acc += w * x[start + i] * std::polar (1.0, -2 * M_PI * hz * (double) i / baseRate);
        wsum += w;
    }
    return 2 * std::abs (acc) / wsum;
}

static double db (double v) { return 20 * std::log10 (v + 1e-15); }

// ---------- checks ----------
static void checkStability (const std::vector<double>& h)
{
    printf ("\n1. Extreme input (white noise at +6 dBFS, full Drive + Push) and silence\n");
    std::vector<double> noise ((size_t) baseRate); unsigned seed = 1;
    for (auto& v : noise) { seed = seed * 1664525u + 1013904223u; v = 2.0 * ((seed >> 8) / 16777216.0 - 0.5) * 2.0; }
    std::vector<double> silence ((size_t) baseRate, 0.0);
    for (int c = 0; c < numCharacters; ++c)
    {
        auto y = run ((Character) c, noise, driveAt (36, 1), h);
        bool finite = true; double peak = 0;
        for (double v : y) { finite &= std::isfinite (v); peak = std::fmax (peak, std::fabs (v)); }
        auto s = run ((Character) c, silence, driveAt (36, 1), h);
        double silencePeak = 0; for (double v : s) silencePeak = std::fmax (silencePeak, std::fabs (v));
        printf ("   %-12s finite: %s   peak %.2f   silence-out peak %.1e\n", names[c], finite ? "yes" : "NO", peak, silencePeak);
    }
}

static void checkNeverSilent (const std::vector<double>& h)
{
    printf ("\n2. A soft note (-40 dBFS, 100 Hz) at full Drive + Push: fundamental vs input (dB)\n");
    auto x = sine (100, -40, 1.0);
    for (int c = 0; c < numCharacters; ++c)
    {
        auto y = run ((Character) c, x, driveAt (36, 1), h);
        printf ("   %-12s %+6.1f dB\n", names[c], db (amplitudeAt (y, 24000, 12000, 100)) - (-40));
    }
}

static void driveTable (const std::vector<double>& h, double push)
{
    printf ("\n3%s. 44 Hz sine at -13 dBFS (the level that reaches the plugin in Logic), Push %s\n", push > 0 ? "b" : "a", push > 0 ? "on" : "off");
    printf ("   %-12s", "Drive dB:"); for (double d = 0; d <= 36; d += 6) printf ("%14.0f", d); printf ("\n");
    auto x = sine (43.654, -13, 1.0);
    const double f0 = 43.654; const size_t start = 24000, len = 12000;
    for (int c = 0; c < numCharacters; ++c)
    {
        printf ("   %-12s", names[c]);
        for (double d = 0; d <= 36; d += 6)
        {
            auto y = run ((Character) c, x, driveAt (d, push), h);
            double a1 = amplitudeAt (y, start, len, f0), power = 0;
            for (int k = 2; k <= 15; ++k) { double a = amplitudeAt (y, start, len, k * f0); power += a * a; }
            printf ("   %4.0f%% %+3.0f/%+3.0f", 100 * std::sqrt (power) / a1,
                    db (amplitudeAt (y, start, len, 2 * f0) / a1), db (amplitudeAt (y, start, len, 3 * f0) / a1));
        }
        printf ("\n");
    }
    printf ("   (each cell: THD, then 2nd/3rd harmonic in dB vs the note)\n");
}

static void checkAliasing (const std::vector<double>& h)
{
    printf ("\n4. Aliasing: 4,987 Hz sine at -13 dBFS, full Drive. Loudest tone that isn't a harmonic, dB vs the note\n");
    const double f0 = 4987.0; auto x = sine (f0, -13, 1.0);
    for (int c = 0; c < numCharacters; ++c)
    {
        printf ("   %-12s", names[c]);
        for (double push : { 0.0, 1.0 })
        {
            auto y = run ((Character) c, x, driveAt (36, push), h);
            const size_t start = 24000, len = 16384;
            double a1 = amplitudeAt (y, start, len, f0), worst = 0;
            for (double hz = 40; hz < 20000; hz += 2.93)
            {
                double nearestHarmonic = std::round (hz / f0) * f0;
                if (std::fabs (hz - nearestHarmonic) < 60) continue;
                worst = std::fmax (worst, amplitudeAt (y, start, len, hz));
            }
            printf ("   Push %s: %6.1f dB", push > 0 ? "on " : "off", db (worst / a1));
        }
        printf ("\n");
    }
}

// 2nd harmonic vs the note over exactly one cycle (rectangular DFT over a whole period is
// exact for a periodic signal and ignores any slowly moving offset).
static double secondHarmonicOfCycle (const std::vector<double>& y, size_t start, size_t period)
{
    std::complex<double> h1 = 0, h2 = 0;
    for (size_t i = 0; i < period; ++i)
    {
        const double phase = 2 * M_PI * (double) i / (double) period;
        h1 += y[start + i] * std::polar (1.0, -phase);
        h2 += y[start + i] * std::polar (1.0, -2 * phase);
    }
    return db (std::abs (h2) / std::abs (h1));
}

static void checkTubeMemory (const std::vector<double>& h)
{
    printf ("\n5. Tube's moving bias: 2nd harmonic (thickness) of a loud note's 2nd cycle vs once settled (120 Hz, -13 dBFS)\n");
    auto x = sine (120, -13, 1.0);
    const size_t period = 400;
    for (double drive : { 6.0, 12.0, 18.0, 30.0 })
    {
        auto y = run (Character::tube, x, driveAt (drive, 0), h);
        printf ("   Drive %2.0f dB: 2nd cycle %+5.1f dB, after 0.5 s %+5.1f dB\n", drive,
                secondHarmonicOfCycle (y, period, period), secondHarmonicOfCycle (y, 24000, period));
    }
}

static void checkCost()
{
    printf ("\n6. Cost: nanoseconds per oversampled sample (one channel)\n");
    std::vector<float> x ((size_t) rate);
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (3.0 * std::sin (2 * M_PI * 110 * i / rate));
    for (int c = 0; c < numCharacters; ++c)
    {
        CharacterBank bank; bank.prepare (rate); bank.setDrive ((Character) c, driveAt (24, 0));
        volatile float sink = 0;
        auto t0 = std::chrono::steady_clock::now();
        for (float v : x) sink = sink + bank.process ((Character) c, v);
        double ns = std::chrono::duration<double, std::nano> (std::chrono::steady_clock::now() - t0).count() / x.size();
        printf ("   %-12s %5.1f ns  (stereo at 48 kHz x%d = %.2f%% of one core)\n", names[c], ns, oversampling, ns * 2 * rate / 1e7);
    }
}

int main()
{
    auto h = lowpass();
    checkStability (h);
    checkNeverSilent (h);
    driveTable (h, 0.0);
    driveTable (h, 1.0);
    checkAliasing (h);
    checkTubeMemory (h);
    checkCost();
}
