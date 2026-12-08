// Pruebas del motor DSP de Akuaverb (sin JUCE).
#include "../Source/AkuaverbDSP.h"

#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

static int failures = 0;
#define CHECK(cond, msg) do { if (!(cond)) { std::printf ("FALLA: %s\n", msg); ++failures; } else std::printf ("ok:    %s\n", msg); } while (0)

// RT60 estimado con integración de Schroeder (ajuste entre -5 y -25 dB, extrapolado)
static float estimateRT60 (const std::vector<float>& ir, float fs)
{
    std::vector<double> edc (ir.size());
    double acc = 0;
    for (int i = (int) ir.size() - 1; i >= 0; --i) { acc += (double) ir[i] * ir[i]; edc[i] = acc; }
    int i5 = -1, i25 = -1;
    for (size_t i = 0; i < edc.size(); ++i)
    {
        const double db = 10.0 * std::log10 (edc[i] / edc[0] + 1e-30);
        if (i5 < 0 && db <= -5.0)   i5 = (int) i;
        if (i25 < 0 && db <= -25.0) { i25 = (int) i; break; }
    }
    return 3.0f * (float) (i25 - i5) / fs; // 20 dB -> 60 dB
}

int main()
{
    const float fs = 48000.0f;

    // 1) RT60 acorde al parámetro de decay
    for (float target : { 1.0f, 2.5f, 6.0f })
    {
        akua::Akuaverb rv;
        rv.prepare (fs);
        akua::Params p;
        p.mix = 1.0f; p.decaySec = target; p.dampHz = 20000.0f; p.lowCutHz = 10.0f; p.mod = 0.0f;
        rv.setParams (p, true);

        const int len = (int) (fs * (target * 2.0f + 2.0f));
        std::vector<float> inL (len, 0.0f), inR (len, 0.0f), oL (len), oR (len);
        inL[0] = inR[0] = 1.0f;
        rv.process (inL.data(), inR.data(), oL.data(), oR.data(), len);

        const float rt = estimateRT60 (oL, fs);
        std::printf ("  decay objetivo %.1f s -> medido %.2f s\n", target, rt);
        CHECK (std::fabs (rt - target) < 0.2f * target, "RT60 dentro de +-20% del objetivo");
    }

    // 2) Estabilidad con ruido y decay máximo + barrido de parámetros, sin NaN ni explosión
    {
        akua::Akuaverb rv;
        rv.prepare (fs);
        std::mt19937 rng (1);
        std::uniform_real_distribution<float> u (-1.0f, 1.0f), r01 (0.0f, 1.0f);
        const int block = 256, blocks = (int) (fs * 30.0f) / block;
        std::vector<float> l (block), r (block);
        float peak = 0.0f;
        bool finite = true;
        for (int b = 0; b < blocks; ++b)
        {
            akua::Params p;
            p.predelayMs = r01 (rng) * 200.0f;
            p.size = 0.5f + r01 (rng) * 1.5f;
            p.decaySec = (b < blocks / 2) ? 20.0f : 0.2f + r01 (rng) * 19.8f;
            p.dampHz = 1000.0f + r01 (rng) * 19000.0f;
            p.lowCutHz = 20.0f + r01 (rng) * 980.0f;
            p.mod = r01 (rng); p.diffusion = r01 (rng); p.width = r01 (rng); p.mix = r01 (rng);
            if (b % 50 == 0) rv.setParams (p);
            for (int i = 0; i < block; ++i) { l[i] = 0.5f * u (rng); r[i] = 0.5f * u (rng); }
            rv.process (l.data(), r.data(), l.data(), r.data(), block); // in-place
            for (int i = 0; i < block; ++i)
            {
                if (! std::isfinite (l[i]) || ! std::isfinite (r[i])) finite = false;
                peak = std::max ({ peak, std::fabs (l[i]), std::fabs (r[i]) });
            }
        }
        std::printf ("  pico máximo: %.2f\n", peak);
        CHECK (finite, "sin NaN/Inf con parámetros aleatorios");
        CHECK (peak < 8.0f, "sin explosión de nivel con decay 20 s y ruido");
    }

    // 3) Mix = 0 deja pasar la señal seca intacta
    {
        akua::Akuaverb rv;
        rv.prepare (fs);
        akua::Params p; p.mix = 0.0f;
        rv.setParams (p, true);
        std::vector<float> l (1024), r (1024), l0, r0;
        for (int i = 0; i < 1024; ++i) { l[i] = std::sin (0.05f * i); r[i] = std::cos (0.03f * i); }
        l0 = l; r0 = r;
        rv.process (l.data(), r.data(), l.data(), r.data(), 1024);
        float maxErr = 0;
        for (int i = 0; i < 1024; ++i) maxErr = std::max ({ maxErr, std::fabs (l[i] - l0[i]), std::fabs (r[i] - r0[i]) });
        CHECK (maxErr < 1e-6f, "mix 0% = señal seca idéntica");
    }

    // 4) Otras frecuencias de muestreo
    for (float sr : { 44100.0f, 96000.0f, 192000.0f })
    {
        akua::Akuaverb rv;
        rv.prepare (sr);
        akua::Params p; p.mix = 1.0f; p.decaySec = 3.0f;
        rv.setParams (p, true);
        std::vector<float> l ((int) sr, 0.0f), r ((int) sr, 0.0f), ol (l.size()), orr (l.size());
        l[0] = r[0] = 1.0f;
        rv.process (l.data(), r.data(), ol.data(), orr.data(), (int) l.size());
        bool ok = true; float e = 0;
        for (float v : ol) { if (! std::isfinite (v)) ok = false; e += v * v; }
        char msg[64]; std::snprintf (msg, sizeof msg, "%.0f Hz: salida finita y con energía", sr);
        CHECK (ok && e > 1e-6f, msg);
    }

    std::printf (failures ? "\n%d prueba(s) fallaron\n" : "\nTodas las pruebas pasaron\n", failures);
    return failures ? 1 : 0;
}
