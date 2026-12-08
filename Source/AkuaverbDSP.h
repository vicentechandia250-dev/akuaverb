// Akuaverb - motor DSP de reverb (sin dependencias de JUCE)
// Arquitectura: pre-delay -> difusión (allpass en serie) -> FDN de 8 líneas
// con matriz de Hadamard, damping de agudos, modulación -> low cut -> ancho -> mix.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace akua
{

struct Params
{
    float predelayMs = 20.0f;   // 0..200
    float size       = 1.0f;    // 0.5..2.0 (escala de las longitudes de las líneas)
    float decaySec   = 2.5f;    // RT60 en graves/medios, 0.2..20
    float dampHz     = 8000.0f; // frecuencia del filtro de agudos en el lazo
    float lowCutHz   = 80.0f;   // pasa-altos sobre la señal húmeda
    float mod        = 0.3f;    // 0..1
    float diffusion  = 0.7f;    // 0..1
    float width      = 1.0f;    // 0..1
    float mix        = 0.3f;    // 0..1
};

class Akuaverb
{
public:
    static constexpr int N = 8;

    void prepare (double sampleRate)
    {
        fs = (float) sampleRate;
        smoothK = 1.0f - std::exp (-1.0f / (0.05f * fs)); // ~50 ms

        const int maxPre = (int) (0.2f * fs) + 8;
        preL.prepare (maxPre);
        preR.prepare (maxPre);
        maxPreSamples = (float) (maxPre - 4);

        const float sr48 = fs / 48000.0f;
        for (int i = 0; i < N; ++i)
        {
            baseLen[i] = kBase[i] * sr48;
            // tamaño máx 2.0 + modulación + margen
            line[i].prepare ((int) (baseLen[i] * 2.0f) + 64);
        }

        const float sr44 = fs / 44100.0f;
        for (int i = 0; i < 4; ++i)
        {
            apL[i].prepare (std::max (2, (int) (kApL[i] * sr44)));
            apR[i].prepare (std::max (2, (int) (kApR[i] * sr44)));
        }

        for (int i = 0; i < N; ++i)
            phase[i] = (float) i / (float) N;

        setParams (Params {}, true);
        reset();
    }

    void reset()
    {
        preL.clear();
        preR.clear();
        for (auto& l : line) l.clear();
        for (auto& a : apL) a.clear();
        for (auto& a : apR) a.clear();
        lp.fill (0.0f);
        hpStateL = hpStateR = 0.0f;
        coefCounter = 0;
    }

    void setParams (const Params& p, bool jump = false)
    {
        pre.set (p.predelayMs, jump);
        siz.set (p.size, jump);
        dec.set (p.decaySec, jump);
        dmp.set (p.dampHz, jump);
        loc.set (p.lowCutHz, jump);
        mdl.set (p.mod, jump);
        dif.set (p.diffusion, jump);
        wid.set (p.width, jump);
        mx.set (p.mix, jump);
        if (jump) coefCounter = 0;
    }

    // Admite procesamiento in-place (in == out). Lee ambas entradas antes de escribir.
    void process (const float* inL, const float* inR, float* outL, float* outR, int numSamples)
    {
        constexpr float twoPi = 6.28318530717958647692f;

        for (int n = 0; n < numSamples; ++n)
        {
            pre.tick (smoothK); siz.tick (smoothK); dec.tick (smoothK);
            dmp.tick (smoothK); loc.tick (smoothK); mdl.tick (smoothK);
            dif.tick (smoothK); wid.tick (smoothK); mx.tick (smoothK);

            if (coefCounter <= 0)
            {
                updateCoefs();
                coefCounter = 32;
            }
            --coefCounter;

            const float dryL = inL[n];
            const float dryR = inR[n];

            // Pre-delay
            preL.push (dryL);
            preR.push (dryR);
            const float pd = std::clamp (pre.cur * 0.001f * fs, 0.0f, maxPreSamples);
            float xl = preL.read (pd);
            float xr = preR.read (pd);

            // Difusión de entrada
            for (auto& a : apL) xl = a.process (xl, apG);
            for (auto& a : apR) xr = a.process (xr, apG);

            // FDN
            std::array<float, N> t;
            for (int i = 0; i < N; ++i)
            {
                phase[i] += kLfoHz[i] / fs;
                if (phase[i] >= 1.0f) phase[i] -= 1.0f;
                const float m = std::sin (twoPi * phase[i]) * modDepth;

                const float d = baseLen[i] * siz.cur;
                const float s = line[i].read (d - 1.0f + m);
                lp[i] = (1.0f - dampA) * s + dampA * lp[i];
                t[i] = lp[i] * g[i];
            }

            // Salidas (antes de mezclar): izquierda con líneas pares, derecha con impares
            const float wl = 0.5f * (t[0] + t[2] - t[4] - t[6]);
            const float wr = 0.5f * (t[1] - t[3] + t[5] - t[7]);

            // Mezcla Hadamard (ortogonal) y realimentación con la entrada
            std::array<float, N> y = t;
            for (int len = 1; len < N; len <<= 1)
                for (int i = 0; i < N; i += len << 1)
                    for (int j = i; j < i + len; ++j)
                    {
                        const float a = y[j], b = y[j + len];
                        y[j]       = a + b;
                        y[j + len] = a - b;
                    }

            for (int i = 0; i < N; ++i)
            {
                const float in = ((i & 1) ? xr : xl) * kInSign[i] * 0.5f;
                line[i].push (y[i] * kHadamardScale + in);
            }

            // Low cut sobre la señal húmeda
            hpStateL += hpA * (wl - hpStateL);
            hpStateR += hpA * (wr - hpStateR);
            float hl = wl - hpStateL;
            float hr = wr - hpStateR;

            // Ancho estéreo (M/S)
            const float mid  = 0.5f * (hl + hr);
            const float side = 0.5f * (hl - hr) * wid.cur;
            hl = mid + side;
            hr = mid - side;

            outL[n] = dryL * dryGain + hl * wetGain;
            outR[n] = dryR * dryGain + hr * wetGain;
        }
    }

private:
    struct Smoothed
    {
        float cur = 0.0f, target = 0.0f;
        void set (float v, bool jump) { target = v; if (jump) cur = v; }
        void tick (float k) { cur += (target - cur) * k; }
    };

    // Línea de retardo con lectura fraccionaria (interpolación lineal)
    struct DelayLine
    {
        std::vector<float> buf;
        int mask = 0, w = 0;
        void prepare (int maxSamples)
        {
            int n = 1;
            while (n < maxSamples + 4) n <<= 1;
            buf.assign ((size_t) n, 0.0f);
            mask = n - 1;
            w = 0;
        }
        void clear() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
        void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
        // d = 0 devuelve la última muestra escrita
        float read (float d) const
        {
            const int   i = (int) d;
            const float f = d - (float) i;
            const float a = buf[(size_t) ((w - 1 - i) & mask)];
            const float b = buf[(size_t) ((w - 2 - i) & mask)];
            return a + (b - a) * f;
        }
    };

    struct Allpass
    {
        std::vector<float> buf;
        int idx = 0;
        void prepare (int len) { buf.assign ((size_t) len, 0.0f); idx = 0; }
        void clear() { std::fill (buf.begin(), buf.end(), 0.0f); idx = 0; }
        float process (float x, float gain)
        {
            const float v = buf[(size_t) idx];
            const float w = x + gain * v;
            buf[(size_t) idx] = w;
            if (++idx >= (int) buf.size()) idx = 0;
            return v - gain * w;
        }
    };

    void updateCoefs()
    {
        constexpr float twoPi = 6.28318530717958647692f;
        const float rt = std::max (dec.cur, 0.05f);
        for (int i = 0; i < N; ++i)
        {
            const float dSec = baseLen[i] * siz.cur / fs;
            g[i] = std::pow (10.0f, -3.0f * dSec / rt); // -60 dB tras rt segundos
        }
        dampA = std::exp (-twoPi * std::clamp (dmp.cur, 200.0f, 0.45f * fs) / fs);
        hpA   = 1.0f - std::exp (-twoPi * std::clamp (loc.cur, 10.0f, 2000.0f) / fs);
        apG   = 0.75f * std::clamp (dif.cur, 0.0f, 1.0f);
        modDepth = std::clamp (mdl.cur, 0.0f, 1.0f) * 8.0f * fs / 48000.0f;
        const float m = std::clamp (mx.cur, 0.0f, 1.0f) * 1.57079632679f;
        dryGain = std::cos (m);
        wetGain = std::sin (m);
    }

    static constexpr float kHadamardScale = 0.35355339059327373f; // 1/sqrt(8)
    static constexpr std::array<float, N> kBase  { 1031, 1327, 1523, 1789, 2053, 2341, 2713, 3079 };
    static constexpr std::array<float, N> kLfoHz { 0.31f, 0.47f, 0.59f, 0.71f, 0.83f, 0.97f, 1.09f, 1.21f };
    static constexpr std::array<float, N> kInSign { 1, 1, -1, 1, 1, -1, -1, -1 };
    static constexpr std::array<int, 4> kApL { 142, 107, 379, 277 };
    static constexpr std::array<int, 4> kApR { 151, 113, 397, 293 };

    float fs = 48000.0f, smoothK = 0.001f, maxPreSamples = 0.0f;
    Smoothed pre, siz, dec, dmp, loc, mdl, dif, wid, mx;
    DelayLine preL, preR;
    std::array<DelayLine, N> line;
    std::array<Allpass, 4> apL, apR;
    std::array<float, N> baseLen {}, g {}, lp {}, phase {};
    float dampA = 0.0f, hpA = 0.0f, apG = 0.5f, modDepth = 0.0f, dryGain = 1.0f, wetGain = 0.0f;
    float hpStateL = 0.0f, hpStateR = 0.0f;
    int coefCounter = 0;
};

} // namespace akua
