// Herramienta de prueba: procesa un WAV (float32 o PCM16/24) con la cadena y escribe un WAV float32.
// Uso: test_chain in.wav out.wav [stopAfter] [spaceMixDb] [outDb] [limiter 0/1]
#include "../Source/VoiceChainDSP.h"
#include <cstdio>
#include <cstdlib>
#include <string>

struct Wav { int sr = 48000, ch = 2; std::vector<float> d; };

static bool readWav (const char* path, Wav& w)
{
    FILE* f = fopen (path, "rb"); if (!f) return false;
    char id[4]; uint32_t sz; fread (id, 1, 4, f); fread (&sz, 4, 1, f); fread (id, 1, 4, f);
    int fmt = 0, bits = 0;
    while (fread (id, 1, 4, f) == 4 && fread (&sz, 4, 1, f) == 1)
    {
        if (!strncmp (id, "fmt ", 4))
        {
            uint16_t af, nc, ba, bp; uint32_t sr, br;
            fread (&af, 2, 1, f); fread (&nc, 2, 1, f); fread (&sr, 4, 1, f); fread (&br, 4, 1, f); fread (&ba, 2, 1, f); fread (&bp, 2, 1, f);
            fmt = af; w.ch = nc; w.sr = (int) sr; bits = bp; fseek (f, (long) sz - 16, SEEK_CUR);
        }
        else if (!strncmp (id, "data", 4))
        {
            const size_t n = sz / (bits / 8);
            w.d.resize (n);
            if (fmt == 3 && bits == 32) fread (w.d.data(), 4, n, f);
            else if (fmt == 1 && bits == 16) { std::vector<int16_t> t (n); fread (t.data(), 2, n, f); for (size_t i = 0; i < n; ++i) w.d[i] = t[i] / 32768.0f; }
            else if (fmt == 1 && bits == 24) { for (size_t i = 0; i < n; ++i) { uint8_t b[3]; fread (b, 1, 3, f); int v = (b[2] << 24 | b[1] << 16 | b[0] << 8) >> 8; w.d[i] = v / 8388608.0f; } }
            else { fclose (f); return false; }
            fclose (f); return true;
        }
        else fseek (f, (long) sz + (sz & 1), SEEK_CUR);
    }
    fclose (f); return false;
}

static void writeWav (const char* path, const Wav& w)
{
    FILE* f = fopen (path, "wb");
    const uint32_t dataBytes = (uint32_t) (w.d.size() * 4), riff = 36 + dataBytes, fmtSz = 16, sr = (uint32_t) w.sr, br = sr * w.ch * 4;
    const uint16_t af = 3, nc = (uint16_t) w.ch, ba = (uint16_t) (w.ch * 4), bp = 32;
    fwrite ("RIFF", 1, 4, f); fwrite (&riff, 4, 1, f); fwrite ("WAVEfmt ", 1, 8, f); fwrite (&fmtSz, 4, 1, f);
    fwrite (&af, 2, 1, f); fwrite (&nc, 2, 1, f); fwrite (&sr, 4, 1, f); fwrite (&br, 4, 1, f); fwrite (&ba, 2, 1, f); fwrite (&bp, 2, 1, f);
    fwrite ("data", 1, 4, f); fwrite (&dataBytes, 4, 1, f); fwrite (w.d.data(), 4, w.d.size(), f); fclose (f);
}

int main (int argc, char** argv)
{
    if (argc < 3) { fprintf (stderr, "uso: test_chain in.wav out.wav [stopAfter] [spaceMixDb] [outDb] [limiter]\n"); return 1; }
    Wav w; if (!readWav (argv[1], w)) { fprintf (stderr, "no se pudo leer %s\n", argv[1]); return 2; }
    vc::Params p;
    if (argc > 3) p.stopAfter = atoi (argv[3]);
    if (argc > 4) p.spaceMixDb = (float) atof (argv[4]);
    if (argc > 5) p.outDb = (float) atof (argv[5]);
    if (argc > 6) p.limiterOn = atoi (argv[6]) != 0;
    if (argc > 7) p.spaceOn = atoi (argv[7]) != 0;
    if (argc > 8) p.cleanAmount = (float) atof (argv[8]);
    if (argc > 9) p.mbAmount = (float) atof (argv[9]);
    const size_t frames = w.d.size() / (size_t) w.ch;
    std::vector<float> L (frames), R (frames);
    for (size_t i = 0; i < frames; ++i) { L[i] = w.d[i * w.ch]; R[i] = w.ch > 1 ? w.d[i * w.ch + 1] : L[i]; }
    vc::Chain chain; chain.prepare (w.sr); chain.setParams (p);
    const int block = 512;
    for (size_t i = 0; i < frames; i += block) chain.process (&L[i], &R[i], (int) std::min<size_t> (block, frames - i));
    Wav o; o.sr = w.sr; o.ch = 2; o.d.resize (frames * 2);
    for (size_t i = 0; i < frames; ++i) { o.d[2 * i] = L[i]; o.d[2 * i + 1] = R[i]; }
    writeWav (argv[2], o);
    fprintf (stderr, "latencia declarada: %d muestras\n", chain.getLatencySamples());
    return 0;
}
