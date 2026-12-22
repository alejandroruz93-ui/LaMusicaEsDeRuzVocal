// LaMusicaEsDeRuzVocal - motor de audio (sin dependencias de JUCE)
// Cadena modelada a partir de mediciones reales de la cadena vocal de Ruz.
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstring>
#include <cstdint>

namespace vc
{
constexpr double kPi = 3.14159265358979323846;
inline float dbToLin (float db) { return std::pow (10.0f, db * 0.05f); }

// ------------------------------------------------------------------ Biquad
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1[2] = { 0, 0 }, z2[2] = { 0, 0 };

    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    void set (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    inline float process (float x, int ch)
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return (float) y;
    }
    void setPeak (double fs, double f0, double gdb, double Q)
    {
        const double A = std::pow (10.0, gdb / 40.0), w0 = 2 * kPi * f0 / fs, al = std::sin (w0) / (2 * Q), cw = std::cos (w0);
        set (1 + al * A, -2 * cw, 1 - al * A, 1 + al / A, -2 * cw, 1 - al / A);
    }
    void setLowShelf (double fs, double f0, double gdb, double Q = 0.7)
    {
        const double A = std::pow (10.0, gdb / 40.0), w0 = 2 * kPi * f0 / fs, al = std::sin (w0) / (2 * Q), cw = std::cos (w0), sq = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * cw + sq), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - sq),
             (A + 1) + (A - 1) * cw + sq, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - sq);
    }
    void setHighShelf (double fs, double f0, double gdb, double Q = 0.7)
    {
        const double A = std::pow (10.0, gdb / 40.0), w0 = 2 * kPi * f0 / fs, al = std::sin (w0) / (2 * Q), cw = std::cos (w0), sq = 2 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * cw + sq), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - sq),
             (A + 1) - (A - 1) * cw + sq, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - sq);
    }
    void setLowpass (double fs, double f0, double Q)
    {
        const double w0 = 2 * kPi * f0 / fs, al = std::sin (w0) / (2 * Q), cw = std::cos (w0);
        set ((1 - cw) / 2, 1 - cw, (1 - cw) / 2, 1 + al, -2 * cw, 1 - al);
    }
    void setHighpass (double fs, double f0, double Q)
    {
        const double w0 = 2 * kPi * f0 / fs, al = std::sin (w0) / (2 * Q), cw = std::cos (w0);
        set ((1 + cw) / 2, -(1 + cw), (1 + cw) / 2, 1 + al, -2 * cw, 1 - al);
    }
};

// Linkwitz-Riley de 4.º orden (24 dB/oct)
struct LR4
{
    Biquad a, b;
    void reset() { a.reset(); b.reset(); }
    void setLP (double fs, double f) { f = std::min (f, 0.45 * fs); a.setLowpass (fs, f, 0.70710678); b.setLowpass (fs, f, 0.70710678); }
    void setHP (double fs, double f) { f = std::min (f, 0.45 * fs); a.setHighpass (fs, f, 0.70710678); b.setHighpass (fs, f, 0.70710678); }
    inline float process (float x, int ch) { return b.process (a.process (x, ch), ch); }
};

struct Crossover
{
    LR4 lp, hp;
    void reset() { lp.reset(); hp.reset(); }
    void set (double fs, double f) { lp.setLP (fs, f); hp.setHP (fs, f); }
    inline void split (float x, int ch, float& lo, float& hi) { lo = lp.process (x, ch); hi = hp.process (x, ch); }
    inline float allpass (float x, int ch) { return lp.process (x, ch) + hp.process (x, ch); }
};

// ------------------------------------------------------------- Compresor
// Detector RMS (ventana 20 ms) -> curva estática con rodilla suave -> suavizado en dB.
// Parametrizado con los valores ajustados a las mediciones.
struct Compressor
{
    float thr = -20, ratio = 2, knee = 6, makeup = 0;
    double attC = 0, relC = 0;
    int win = 960, pos = 0;
    std::vector<double> bl, br;
    double sl = 0, sr = 0;
    float st = 0;
    float lastGR = 0;

    void prepare (double fs, float winMs = 20.0f)
    {
        win = std::max (1, (int) (fs * winMs * 0.001));
        bl.assign ((size_t) win, 0.0); br.assign ((size_t) win, 0.0);
        sl = sr = 0; pos = 0; st = 0;
    }
    void setup (double fs, float t, float r, float attMs, float relMs, float k, float mk)
    {
        thr = t; ratio = r; knee = k; makeup = mk;
        attC = std::exp (-1.0 / (std::max (attMs, 0.05f) * 0.001 * fs));
        relC = std::exp (-1.0 / (std::max (relMs, 0.5f) * 0.001 * fs));
    }
    inline float gainLin (float l, float r)
    {
        const double ql = (double) l * l, qr = (double) r * r;
        sl += ql - bl[(size_t) pos]; bl[(size_t) pos] = ql;
        sr += qr - br[(size_t) pos]; br[(size_t) pos] = qr;
        if (++pos >= win) pos = 0;
        double ms = 0.5 * (sl + sr) / win;
        if (ms < 1e-14) ms = 1e-14;
        const float lev = 10.0f * std::log10 ((float) ms);
        const float over = lev - thr;
        float red;
        if (knee > 0.0f)
        {
            if (over < -knee * 0.5f) red = 0.0f;
            else if (over > knee * 0.5f) red = over;
            else { const float t = over + knee * 0.5f; red = t * t / (2.0f * knee); }
        }
        else red = std::max (over, 0.0f);
        const float target = -(1.0f - 1.0f / ratio) * red;
        const float c = target < st ? (float) attC : (float) relC;
        st = c * st + (1.0f - c) * target;
        lastGR = st;
        return std::pow (10.0f, (st + makeup) * 0.05f);
    }
};

// ------------------------------------------------------------ Utilidades
struct DelayLine
{
    std::vector<float> buf; int w = 0;
    void init (int n) { buf.assign ((size_t) std::max (n, 4), 0.0f); w = 0; }
    inline void push (float x) { buf[(size_t) w] = x; if (++w >= (int) buf.size()) w = 0; }
    inline float read (float d) const
    {
        const int N = (int) buf.size();
        float p = (float) w - d;
        while (p < 0) p += (float) N;
        int i0 = (int) p; const float fr = p - (float) i0;
        if (i0 >= N) i0 -= N;
        int i1 = i0 + 1; if (i1 >= N) i1 = 0;
        return buf[(size_t) i0] * (1.0f - fr) + buf[(size_t) i1] * fr;
    }
    inline float readInt (int d) const
    {
        int p = w - d; if (p < 0) p += (int) buf.size();
        return buf[(size_t) p];
    }
};

// Subida de una octava (shimmer): dos lecturas con fundido cruzado
struct PitchUp
{
    DelayLine d; float grain = 2400, ph = 0;
    void prepare (double fs) { grain = (float) (0.06 * fs); d.init ((int) (grain * 2 + 32)); ph = 0; }
    inline float process (float x)
    {
        d.push (x);
        ph -= 1.0f;                       // relación 2:1 -> el retardo baja 1 muestra por muestra
        if (ph < 0) ph += grain;
        float d1 = ph, d2 = ph + grain * 0.5f; if (d2 >= grain) d2 -= grain;
        const float s1 = std::sin ((float) kPi * d1 / grain), s2 = std::sin ((float) kPi * d2 / grain);
        return d.read (d1 + 2.0f) * s1 * s1 + d.read (d2 + 2.0f) * s2 * s2;
    }
};

struct OnePoleLP
{
    float a = 0, z[2] = { 0, 0 };
    void set (double fs, double f) { a = (float) std::exp (-2.0 * kPi * f / fs); }
    inline float process (float x, int ch) { z[ch] = (1 - a) * x + a * z[ch]; return z[ch]; }
    void reset() { z[0] = z[1] = 0; }
};

struct Allpass
{
    DelayLine d; float g = 0.6f; int len = 100;
    void init (int n, float gain) { len = n; d.init (n + 4); g = gain; }
    inline float process (float x)
    {
        const float y = d.readInt (len);
        const float v = x - g * y;
        d.push (v);
        return y + g * v;
    }
};

// Reverb FDN de 8 lineas (cola larga y ancha)
struct FDNReverb
{
    static constexpr int N = 8;
    DelayLine line[N]; int len[N]; float gain[N]; OnePoleLP damp[N]; float y[N];
    Allpass ap[4];
    double fs = 48000; float rt60 = 7.0f;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        static const int base[N] = { 1499, 1877, 2131, 2411, 2749, 3079, 3407, 3739 };
        for (int i = 0; i < N; ++i)
        {
            len[i] = std::max (32, (int) std::lround (base[i] * fs / 48000.0));
            line[i].init (len[i] + 8); damp[i].set (fs, 5500.0); damp[i].reset(); y[i] = 0;
        }
        static const int apl[4] = { 142, 107, 379, 277 };
        for (int i = 0; i < 4; ++i) ap[i].init ((int) std::lround (apl[i] * fs / 48000.0), 0.6f);
        setDecay (rt60);
    }
    void setDecay (float seconds)
    {
        rt60 = std::max (0.3f, seconds);
        for (int i = 0; i < N; ++i) gain[i] = std::pow (10.0f, -3.0f * (float) len[i] / ((float) fs * rt60));
    }
    inline void process (float in, float& outL, float& outR)
    {
        for (int i = 0; i < 4; ++i) in = ap[i].process (in);
        for (int i = 0; i < N; ++i) y[i] = damp[i].process (line[i].readInt (len[i]), 0);
        // Hadamard 8x8 rapido
        float a[N]; for (int i = 0; i < N; ++i) a[i] = y[i];
        for (int h = 1; h < N; h <<= 1)
            for (int i = 0; i < N; i += h << 1)
                for (int j = i; j < i + h; ++j) { const float u = a[j], v = a[j + h]; a[j] = u + v; a[j + h] = u - v; }
        const float norm = 0.35355339f; // 1/sqrt(8)
        for (int i = 0; i < N; ++i) line[i].push (a[i] * norm * gain[i] + in * 0.25f);
        outL = (y[0] - y[2] + y[4] - y[6]) * 0.5f;
        outR = (y[1] - y[3] + y[5] - y[7]) * 0.5f;
    }
};

// ------------------------------------------------------------ Parametros
struct Params
{
    // 1 CLA (compresor "Push")
    bool  claOn = true;  float claAmount = 1.0f;
    // 2 Corte de medios (CLEAN) - opcional
    float cleanAmount = 0.0f;
    // 3 Cuerpo y brillo (curva OTT)
    float ottAmount = 1.0f;
    // 4 Compresor 4:1 (VC 76)
    bool  vcOn = true;   float vcAmount = 1.0f;
    // 5 Espacio (eco + reverb + shimmer)
    bool  spaceOn = true; float spaceMixDb = -11.5f, spaceDecay = 14.0f, delayMs = 300.0f, feedback = 0.45f, shimmer = 0.25f;
    // 6 Control de graves (C6)
    bool  c6On = true;
    // 7 Limpieza (Pro EQ)
    bool  hpfOn = true;  float hpfHz = 75.0f;
    bool  lpfOn = true;  float lpfHz = 15170.0f;
    // 8 Multibanda
    bool  mbOn = true;   float mbAmount = 1.0f;
    // 9 Graves (Bass Punch)
    float bassPunchDb = 2.4f;
    // 10 Salida
    float outDb = 0.0f;  float ceilingDb = 0.0f; bool limiterOn = true;
    // pruebas: detener la cadena tras la etapa N (99 = completa)
    int stopAfter = 99;
};

// ------------------------------------------------------------ Cadena completa
class Chain
{
public:
    static constexpr float kSpaceCalib = 2.2f;    // calibrado en Tools/test_chain.cpp
    static constexpr float kClaLowDb = -1.5f;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        cla.prepare (fs); vc.prepare (fs); maxi.prepare (fs, 10.0f); c6.prepare (fs);
        for (auto& c : mb) c.prepare (fs);
        reverb.prepare (fs);
        const int maxDelay = (int) (1.2 * fs);
        dly[0].init (maxDelay); dly[1].init (maxDelay);
        pitch[0].prepare (fs); pitch[1].prepare (fs);
        inHP.reset(); inLP.reset(); fbHP[0].reset(); fbHP[1].reset(); fbLP[0].reset(); fbLP[1].reset();
        limLook = std::max (8, (int) std::lround (0.0015 * fs));
        limBuf[0].assign ((size_t) limLook + 1, 0.0f); limBuf[1].assign ((size_t) limLook + 1, 0.0f);
        limPeak.assign ((size_t) limLook + 1, 0.0f); limPos = 0; limGain = 1.0f;
        resetFilters();
        paramsDirty = true;
    }

    int getLatencySamples() const { return limLook; }

    void setParams (const Params& p) { P = p; paramsDirty = true; }

    void process (float* L, float* R, int n)
    {
        if (paramsDirty) { updateCoeffs(); paramsDirty = false; }
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            processSample (l, r);
            L[i] = l; R[i] = r;
        }
    }

private:
    double fs = 48000;
    Params P;
    bool paramsDirty = true;

    Compressor cla, vc, maxi, c6, mb[4];
    Biquad claHS, claLS;
    Biquad cleanLS, cleanPK, cleanHS; float cleanGain = 1.0f;
    Biquad ottLS, ottHS; float ottGain = 1.0f;
    Biquad bassLS;
    Crossover c6x;
    LR4 hpf, lpf;
    Crossover x1200, x320, x80, x4000, ap80_lh, ap4000[3], ap80_hi[2], ap320_hi[2];
    FDNReverb reverb;
    DelayLine dly[2]; PitchUp pitch[2];
    Biquad inHP, inLP, fbHP[2], fbLP[2];
    float spaceGain = 0.0f;
    // limitador
    int limLook = 72, limPos = 0; std::vector<float> limBuf[2], limPeak; float limGain = 1.0f;
    float outGain = 1.0f, ceilingLin = 1.0f;

    void resetFilters()
    {
        claHS.reset(); claLS.reset(); cleanLS.reset(); cleanPK.reset(); cleanHS.reset(); ottLS.reset(); ottHS.reset(); bassLS.reset();
        c6x.reset(); hpf.reset(); lpf.reset();
        x1200.reset(); x320.reset(); x80.reset(); x4000.reset(); ap80_lh.reset();
        for (int k = 0; k < 3; ++k) ap4000[k].reset();
        for (int k = 0; k < 2; ++k) { ap80_hi[k].reset(); ap320_hi[k].reset(); }
    }

    void updateCoeffs()
    {
        // 1 CLA: valores ajustados (umbral/relacion/ataque/release/rodilla/ganancia de compensacion)
        cla.setup (fs, -27.5f, 3.41f, 23.4f, 91.0f, 9.7f, 10.42f);
        claHS.setHighShelf (fs, 7000.0, 0.42);
        claLS.setLowShelf (fs, 110.0, kClaLowDb);
        // 2 CLEAN (corte de medios): low shelf 220 Hz -3.4, campana 410 Hz -2 (Q .34), high shelf 3.8 kHz +2.6, -1.3 dB
        const float cA = P.cleanAmount;
        cleanLS.setLowShelf (fs, 220.0, -3.4 * cA); cleanPK.setPeak (fs, 410.0, -2.0 * cA, 0.34); cleanHS.setHighShelf (fs, 3800.0, 2.6 * cA);
        cleanGain = dbToLin (-1.3f * cA);
        // 3 OTT: low shelf 95 Hz +4.63, high shelf 2.26 kHz +4.61, +1.35 dB
        const float oA = P.ottAmount;
        ottLS.setLowShelf (fs, 94.8, 4.63 * oA); ottHS.setHighShelf (fs, 2259.7, 4.61 * oA); ottGain = dbToLin (1.35f * oA);
        // 4 VC 76
        vc.setup (fs, -22.1f, 3.74f, 5.1f, 43.0f, 11.1f, 6.4f);
        maxi.setup (fs, -15.6f, 2.69f, 0.5f, 6.0f, 4.0f, 1.12f);
        // 5 Espacio
        reverb.setDecay (P.spaceDecay);
        spaceGain = dbToLin (P.spaceMixDb) * kSpaceCalib;
        inHP.setHighpass (fs, 150.0, 0.7071); inLP.setLowpass (fs, 6000.0, 0.7071);
        for (int c = 0; c < 2; ++c) { fbHP[c].setHighpass (fs, 120.0, 0.7071); fbLP[c].setLowpass (fs, 5500.0, 0.7071); }
        // 6 C6: banda de graves < 92 Hz
        c6x.set (fs, 92.0);
        c6.setup (fs, -29.8f, 2.0f, 35.0f, 40.0f, 0.5f, 0.0f);
        // 7 Limpieza
        hpf.setHP (fs, P.hpfHz); lpf.setLP (fs, P.lpfHz);
        // 8 Multibanda: cruces 80 / 320 / 1200 / 4000 Hz
        x1200.set (fs, 1200); x320.set (fs, 320); x80.set (fs, 80); x4000.set (fs, 4000);
        ap80_lh.set (fs, 80);
        for (int k = 0; k < 3; ++k) ap4000[k].set (fs, 4000);
        for (int k = 0; k < 2; ++k) { ap80_hi[k].set (fs, 80); ap320_hi[k].set (fs, 320); }
        mb[0].setup (fs, -22.0f, 1.25f, 15.0f, 150.0f, 6.0f, 0.0f);   // LM  80-320
        mb[1].setup (fs, -24.0f, 1.7f, 10.0f, 120.0f, 8.0f, 0.0f);   // M   320-1200
        mb[2].setup (fs, -30.0f, 1.02f, 10.0f, 120.0f, 6.0f, 0.0f);  // HM  1200-4000
        mb[3].setup (fs, -21.0f, 1.35f, 5.0f, 80.0f, 8.0f, 0.0f);     // H   >4000
        // 9 Bass punch
        bassLS.setLowShelf (fs, 65.0, P.bassPunchDb);
        // 10 salida
        outGain = dbToLin (P.outDb); ceilingLin = dbToLin (P.ceilingDb);
    }

    inline void applyComp (Compressor& c, float amount, float& l, float& r)
    {
        const float g = c.gainLin (l, r);
        const float ge = 1.0f + amount * (g - 1.0f);
        l *= ge; r *= ge;
    }

    void processSample (float& l, float& r)
    {
        int stage = 0;
        auto done = [&]() { return ++stage >= P.stopAfter; };
        // 1 CLA
        if (P.claOn) { applyComp (cla, P.claAmount, l, r); l = claHS.process (claLS.process (l, 0), 0); r = claHS.process (claLS.process (r, 1), 1); }
        if (done()) return;
        // 2 CLEAN (corte de medios)
        if (P.cleanAmount > 0.001f)
        {
            l = cleanHS.process (cleanPK.process (cleanLS.process (l, 0), 0), 0) * cleanGain;
            r = cleanHS.process (cleanPK.process (cleanLS.process (r, 1), 1), 1) * cleanGain;
        }
        if (done()) return;
        // 3 Cuerpo y brillo
        if (P.ottAmount > 0.001f)
        {
            l = ottHS.process (ottLS.process (l, 0), 0) * ottGain;
            r = ottHS.process (ottLS.process (r, 1), 1) * ottGain;
        }
        if (done()) return;
        // 4 VC 76
        if (P.vcOn) { applyComp (vc, P.vcAmount, l, r); applyComp (maxi, P.vcAmount, l, r); l = softClip (l); r = softClip (r); }
        if (done()) return;
        // 5 Espacio (paralelo)
        if (P.spaceOn)
        {
            float in = inLP.process (inHP.process (0.5f * (l + r), 0), 0);
            const float Td = P.delayMs * 0.001f * (float) fs;
            const float oL = dly[0].read (Td), oR = dly[1].read (Td * 1.08f);
            const float sh = P.shimmer;
            float fL = fbLP[0].process (fbHP[0].process (oL, 0), 0), fR = fbLP[1].process (fbHP[1].process (oR, 1), 1);
            fL = (1.0f - sh) * fL + sh * pitch[0].process (fL);
            fR = (1.0f - sh) * fR + sh * pitch[1].process (fR);
            dly[0].push (in + P.feedback * fR);
            dly[1].push (P.feedback * fL);
            float rL, rR; reverb.process (0.5f * in + 0.25f * (oL + oR), rL, rR);
            const float wl = (0.6f * oL + 1.0f * rL) * spaceGain, wr = (0.6f * oR + 1.0f * rR) * spaceGain;
            const float xa = 0.1f, nrm = 1.0f / std::sqrt (1.0f + xa * xa);
            l += (wl + xa * wr) * nrm; r += (wr + xa * wl) * nrm;
        }
        if (done()) return;
        // 6 C6 (graves < 92 Hz)
        if (P.c6On)
        {
            float lo[2], hi[2]; c6x.split (l, 0, lo[0], hi[0]); c6x.split (r, 1, lo[1], hi[1]);
            const float g = c6.gainLin (lo[0], lo[1]);
            l = lo[0] * g + hi[0]; r = lo[1] * g + hi[1];
        }
        l = softClip0 (l); r = softClip0 (r);   // L4 interno: techo 0 dBFS
        if (done()) return;
        // 7 Limpieza (HPF / LPF 24 dB/oct)
        if (P.hpfOn) { l = hpf.process (l, 0); r = hpf.process (r, 1); }
        if (P.lpfOn) { l = lpf.process (l, 0); r = lpf.process (r, 1); }
        if (done()) return;
        // 8 Multibanda
        if (P.mbOn) multiband (l, r);
        if (done()) return;
        // 9 Bass punch
        if (std::abs (P.bassPunchDb) > 0.01f) { l = bassLS.process (l, 0); r = bassLS.process (r, 1); }
        if (done()) return;
        // 10 Salida + limitador
        l *= outGain; r *= outGain;
        if (P.limiterOn) limiter (l, r);
    }

    static inline float softClip0 (float x)
    {
        const float k = 0.7f, c = 1.0f, a = std::abs (x);
        if (a <= k) return x;
        const float y = k + (c - k) * std::tanh ((a - k) / (c - k));
        return x < 0 ? -y : y;
    }

    // Maximizer: recorte suave de los picos mas altos (techo ~ +4 dBFS, medido en tu cadena)
    static inline float softClip (float x)
    {
        const float k = 0.8f, c = 1.61f, a = std::abs (x);
        if (a <= k) return x;
        const float y = k + (c - k) * std::tanh ((a - k) / (c - k));
        return x < 0 ? -y : y;
    }

    void multiband (float& l, float& r)
    {
        float in[2] = { l, r }, out[2];
        for (int c = 0; c < 2; ++c)
        {
            float lowS, highS; x1200.split (in[c], c, lowS, highS);
            float ll, lh; x320.split (lowS, c, ll, lh);
            float b0, b1; x80.split (ll, c, b0, b1);
            float b2 = ap80_lh.allpass (lh, c);
            float b3, b4; x4000.split (highS, c, b3, b4);
            // compensacion de fase para suma plana
            b0 = ap4000[0].allpass (b0, c); b1 = ap4000[1].allpass (b1, c); b2 = ap4000[2].allpass (b2, c);
            b3 = ap320_hi[0].allpass (ap80_hi[0].allpass (b3, c), c); b4 = ap320_hi[1].allpass (ap80_hi[1].allpass (b4, c), c);
            bands[c][0] = b0; bands[c][1] = b1; bands[c][2] = b2; bands[c][3] = b3; bands[c][4] = b4;
        }
        for (int k = 0; k < 4; ++k)
        {
            const float g = mb[k].gainLin (bands[0][k + 1], bands[1][k + 1]);
            const float ge = 1.0f + P.mbAmount * (g - 1.0f);
            bands[0][k + 1] *= ge; bands[1][k + 1] *= ge;
        }
        for (int c = 0; c < 2; ++c) out[c] = bands[c][0] + bands[c][1] + bands[c][2] + bands[c][3] + bands[c][4];
        l = out[0]; r = out[1];
    }
    float bands[2][5] = {};

    void limiter (float& l, float& r)
    {
        const size_t N = (size_t) limLook + 1;
        limBuf[0][(size_t) limPos] = l; limBuf[1][(size_t) limPos] = r;
        limPeak[(size_t) limPos] = std::max (std::abs (l), std::abs (r));
        float pk = 0; for (size_t i = 0; i < N; ++i) pk = std::max (pk, limPeak[i]);
        const float tgt = pk > ceilingLin ? ceilingLin / pk : 1.0f;
        if (tgt < limGain) limGain += (tgt - limGain) * (1.0f - std::exp (-3.0f / (float) limLook));
        else limGain += (tgt - limGain) * (1.0f - std::exp (-1.0f / (0.08f * (float) fs)));
        int rd = limPos + 1; if (rd >= (int) N) rd = 0;   // muestra mas antigua = retardada
        l = limBuf[0][(size_t) rd] * limGain; r = limBuf[1][(size_t) rd] * limGain;
        l = std::max (-ceilingLin, std::min (ceilingLin, l)); r = std::max (-ceilingLin, std::min (ceilingLin, r));
        if (++limPos >= (int) N) limPos = 0;
    }
};
} // namespace vc
