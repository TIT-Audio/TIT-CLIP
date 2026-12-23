#include "../Source/TitClipCore.h"
#include <cstdio>
using namespace titclip;
static int fails = 0;
static void chk (const char* n, float got, float want, float tol) { const bool ok = std::abs (got - want) <= tol; if (! ok) ++fails; std::printf ("%s %-34s got %.4f want %.4f\n", ok ? "ok  " : "FAIL", n, got, want); }
int main()
{
    AnalogCurve a;
    chk ("analog u=0.5 lineal", a.v (0.5f, true), 0.5f, 0.002f);
    chk ("analog u=0.9 +", a.v (0.9f, true), 0.837f, 0.01f); chk ("analog u=0.9 -", a.v (0.9f, false), 0.825f, 0.01f);
    chk ("analog u=1.69 +", a.v (1.69f, true), 0.945f, 0.01f); chk ("analog u=3.4 -", a.v (3.4f, false), 0.974f, 0.006f);
    chk ("analog u=13.8 +", a.v (13.8f, true), 0.995f, 0.004f); chk ("analog u=500", a.v (500.f, true), 0.998f, 0.002f);
    // Hard
    DigitalCurve d; d.build (Hard, 0.f); chk ("hard u=0.9", d.v (0.9f), 0.9f, 1e-4f); chk ("hard u=2", d.v (2.f), 1.f, 1e-6f);
    d.build (Classic, 0.f); chk ("classic 0 % u=0.9", d.v (0.9f), 0.9f, 0.005f);
    d.build (Classic, 25.f); chk ("classic 25 % u=0.5", d.v (0.5f), 0.5105f, 0.01f); chk ("classic 25 % u=0.9", d.v (0.9f), 0.9195f, 0.01f);
    d.build (Classic, 50.f); chk ("classic 50 % u=0.3", d.v (0.3f), 0.3248f, 0.01f); chk ("classic 50 % u=0.7", d.v (0.7f), 0.7571f, 0.01f);
    d.build (Classic, 75.f); chk ("classic 75 % u=0.3", d.v (0.3f), 0.4115f, 0.01f); chk ("classic 75 % u=0.7", d.v (0.7f), 0.8634f, 0.01f);
    d.build (Classic, 99.f); chk ("classic 99 % u=0.3", d.v (0.3f), 0.6549f, 0.01f); chk ("classic 99 % u=0.7", d.v (0.7f), 0.9486f, 0.01f);
    d.build (Pro, 26.f); chk ("pro 26 % u=0.2", d.v (0.2f), 0.2866f, 0.01f); chk ("pro 26 % u=0.6", d.v (0.6f), 0.8341f, 0.01f); chk ("pro 26 % u=0.8", d.v (0.8f), 0.9659f, 0.01f);
    d.build (Pro, 51.f); chk ("pro 51 % u=0.3", d.v (0.3f), 0.5981f, 0.01f); chk ("pro 51 % u=0.6", d.v (0.6f), 0.9115f, 0.01f);
    d.build (Pro, 75.f); chk ("pro 75 % u=0.1", d.v (0.1f), 0.2839f, 0.01f); chk ("pro 75 % u=0.3", d.v (0.3f), 0.7066f, 0.01f); chk ("pro 75 % u=0.5", d.v (0.5f), 0.8911f, 0.01f);
    // cadena: techo, ganancias, simetria, ceiling
    Clipper c; Params p; p.mode = Digital; p.type = Hard; p.thrDb = -6.f; p.inDb = 6.f; p.outDb = 0.f; c.update (p);
    chk ("hard chain: x=1 -> techo -6 dB", c.process (1.f), dbToLin (-6.f), 1e-4f); chk ("hard chain: x=-1", c.process (-1.f), -dbToLin (-6.f), 1e-4f);
    chk ("hard chain: x=0.1 (pre 0.2 < 0.5)", c.process (0.1f), 0.1f * dbToLin (6.f), 1e-4f);
    p.outDb = -3.f; p.ceilOn = true; p.ceilDb = -10.f; c.update (p); chk ("ceiling recorta la salida", c.process (1.f), dbToLin (-10.f), 1e-4f);
    p = Params(); p.mode = Analog; p.thrDb = -12.f; c.update (p); chk ("analog thr -12, pico muy alto", c.process (4.f), dbToLin (-12.f) * 0.9955f, 0.003f);
    chk ("analog bajo nivel sin cambio", c.process (0.05f), 0.05f, 1e-5f);
    {   // GR: por debajo del recorte no hay reduccion; por encima si
        Clipper k; Params q; q.mode = Digital; q.type = Hard; q.thrDb = 0.f; k.update (q);
        float gr = 1.f; k.process (0.5f, gr); chk ("GR hard bajo el techo = 0 dB", linToDb (gr), 0.f, 1e-3f);
        gr = 1.f; k.process (2.f, gr); chk ("GR hard x=2 -> 6 dB", linToDb (gr), 6.02f, 0.05f);
        q.mode = Analog; q.thrDb = -6.f; k.update (q); gr = 1.f; k.process (0.1f, gr); chk ("GR analog bajo 60 % = 0 dB", linToDb (gr), 0.f, 1e-3f);
    }
    std::printf (fails ? "\n%d FALLOS\n" : "\ntodo bien\n", fails); return fails != 0;
}
