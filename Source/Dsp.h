#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace hmps
{
constexpr double pi = 3.14159265358979323846;
constexpr int firTaps = 127;
constexpr int firDelay = (firTaps - 1) / 2;

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    float process (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
    void pass (double sr, double f, double q, bool high)
    {
        const double w = 2 * pi * std::min (f, sr * 0.45) / sr, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
        const double k = high ? 1 + c : 1 - c;
        b0 = b2 = 0.5 * k / a0;
        b1 = (high ? -k : k) / a0;
        a1 = -2 * c / a0;
        a2 = (1 - al) / a0;
    }
    void firstOrderHigh (double sr, double f)
    {
        const double t = std::tan (pi * std::min (f, sr * 0.45) / sr);
        b0 = 1 / (1 + t); b1 = -b0; b2 = 0;
        a1 = (t - 1) / (t + 1); a2 = 0;
    }
};

// Same order and constants as the web app: triode, then pentode, then tape. Amounts are 0..1.
inline float shape (float in, float t, float p, float tp)
{
    float x = std::clamp (in, -1.0f, 1.0f);
    if (t > 0)  x = x + t * 0.45f * x * x - t * 0.12f * x * x * x;
    if (p > 0)  { const float k = 1 + p * 2.2f;   const float y = std::tanh (x * k) / std::tanh (k); x += std::min (1.0f, p * 100) * (y - x); }
    if (tp > 0) { const float k = 1 + tp * 1.9f;  const float y = std::atan (x * k) / std::atan (k); x += std::min (1.0f, tp * 100) * (y - x); }
    return std::clamp (x, -1.0f, 1.0f);
}

// 127-tap Blackman windowed-sinc, unity DC gain
struct Fir
{
    std::array<float, firTaps> h {};
    std::array<float, firTaps * 2> z {};
    int pos = 0;
    void design (double sr, double cutoff)
    {
        const double fc = std::min (cutoff, sr * 0.45) / sr;
        double sum = 0;
        for (int i = 0; i < firTaps; ++i)
        {
            const int n = i - firDelay;
            const double s = n == 0 ? 2 * fc : std::sin (2 * pi * fc * n) / (pi * n);
            const double w = 0.42 - 0.5 * std::cos (2 * pi * i / (firTaps - 1)) + 0.08 * std::cos (4 * pi * i / (firTaps - 1));
            h[i] = (float) (s * w);
            sum += s * w;
        }
        for (auto& v : h) v = (float) (v / sum);
        reset();
    }
    void reset() { z.fill (0); pos = 0; }
    float process (float x)
    {
        pos = pos == 0 ? firTaps - 1 : pos - 1;
        z[pos] = z[pos + firTaps] = x;
        float y = 0;
        for (int i = 0; i < firTaps; ++i) y += h[i] * z[pos + i];
        return y;
    }
};

// Stereo-linked peak limiter: instant attack, 60 ms release, -0.3 dBFS ceiling
struct Limiter
{
    float gain = 1, rel = 0;
    void prepare (double sr) { rel = (float) std::exp (-1.0 / (0.06 * sr)); gain = 1; }
    float next (float peak)
    {
        const float ceiling = 0.96605f;
        const float target = peak > ceiling ? ceiling / peak : 1.0f;
        gain = target < gain ? target : target + (gain - target) * rel;
        return gain;
    }
};

// Test sine and demo groove from the web app
struct TestSource
{
    double sr = 48000, sinePh = 0, kickPh = 0, bassPh = 0;
    long long n = 0;
    unsigned seed = 1;
    Biquad bassLp, hatHp;
    void prepare (double s) { sr = s; hatHp.pass (sr, 6500, 1.122, true); reset(); }
    void reset() { sinePh = kickPh = bassPh = 0; n = 0; bassLp.reset(); hatHp.reset(); }
    static double ramp (double a, double b, double t, double len) { return a * std::pow (b / a, std::min (1.0, t / len)); }
    float sine()
    {
        const float y = (float) (0.45 * std::sin (2 * pi * sinePh));
        sinePh = std::fmod (sinePh + 220.0 / sr, 1.0);
        return y;
    }
    float demo()
    {
        static const double notes[8] = { 55, 55, 65.41, 55, 73.42, 55, 82.41, 65.41 };
        const long long stepLen = (long long) (0.13 * sr);
        const int step = (int) ((n / stepLen) % 16);
        const long long i = n % stepLen;
        const double tStep = i / sr;
        double y = 0;

        const double tKick = ((n % (stepLen * 4))) / sr;
        if (tKick < 1.0 / sr) kickPh = 0;
        if (tKick < 0.26)
        {
            y += std::sin (2 * pi * kickPh) * ramp (0.65, 0.001, tKick, 0.24);
            kickPh += ramp (140, 42, tKick, 0.14) / sr;
        }
        const double tBass = (n % (stepLen * 2)) / sr;
        if (tBass < 1.0 / sr) { bassPh = 0; bassLp.reset(); }
        if (tBass < 0.24)
        {
            if ((n % 16) == 0 || tBass < 1.0 / sr) bassLp.pass (sr, ramp (620, 180, tBass, 0.2), 1.122, false);
            const double f = notes[(step / 2) % 8];
            y += bassLp.process ((float) (2 * bassPh - 1)) * ramp (0.24, 0.001, tBass, 0.22);
            bassPh = std::fmod (bassPh + f / sr, 1.0);
        }
        float hat = 0;
        if ((step % 2) == 1 && tStep < 0.05)
        {
            seed = seed * 1664525u + 1013904223u;
            hat = (float) (((seed >> 8) / 8388608.0 - 1.0) * std::exp (-tStep / (0.05 * 0.25)));
        }
        y += 0.18 * hatHp.process (hat);
        n = (n + 1) % (stepLen * 16);
        return (float) y;
    }
};
}
