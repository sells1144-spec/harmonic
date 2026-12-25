#include "../Source/Dsp.h"
#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstdio>
int main()
{
    using namespace hmps;
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        Fir f; f.design (sr, 18000);
        int peakAt = 0; float best = 0, dc = 0;
        for (int i = 0; i < 300; ++i) { float y = f.process (i == 0 ? 1.0f : 0.0f); dc += y; if (std::fabs (y) > best) { best = std::fabs (y); peakAt = i; } }
        assert (peakAt == firDelay && std::fabs (dc - 1) < 1e-4);

        Biquad a, b; a.firstOrderHigh (sr, 100); b.pass (sr, 100, 1.0, true);
        double pk = 0;
        for (int i = 0; i < (int) sr; ++i) { float y = b.process (a.process ((float) std::sin (2 * pi * 100 * i / sr))); if (i > sr / 2) pk = std::max (pk, (double) std::fabs (y)); }
        assert (std::fabs (20 * std::log10 (pk) + 3.01) < 0.1); // 3rd-order Butterworth: -3 dB at cutoff

        TestSource s; s.prepare (sr);
        for (int i = 0; i < (int) (sr * 5); ++i) { float y = s.demo(); assert (std::isfinite (y) && std::fabs (y) < 1.5f); }
    }
    assert (shape (0.5f, 0, 0, 0) == 0.5f);
    for (float x = -2; x <= 2; x += 0.01f) assert (std::fabs (shape (x, 1, 1, 1)) <= 1);
    Limiter l; l.prepare (48000); assert (l.next (2.0f) * 2.0f <= 0.9662f);
    std::puts ("DSP tests passed");
}
