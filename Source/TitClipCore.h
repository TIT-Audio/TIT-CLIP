#pragma once
// TIT CLIP - nucleo de proceso (sin JUCE, para poder probarlo fuera del plugin)
// Dos modos, los dos son curvas estaticas sin memoria (el recorte no tiene ataque ni liberacion):
//   Analog  : curva suave medida, ceiling = threshold, pequeña asimetria entre semiondas
//   Digital : Hard / Soft Classic / Soft Pro, con Saturator, clip level y ceiling opcional
// Todo se calcula a la frecuencia sobremuestreada; el sobremuestreo lo hace el plugin.
#include <cmath>
#include <algorithm>
#include <vector>

namespace titclip
{
inline float dbToLin (float d) { return std::pow (10.f, d * 0.05f); }
inline float linToDb (float v) { return 20.f * std::log10 (std::max (v, 1e-9f)); }

enum Mode { Analog = 0, Digital = 1 };
enum Type { Hard = 0, Classic = 1, Pro = 2 };

struct Params
{
    int   mode = Analog;
    float inDb = 0.f;        // Drive (analog) / Input gain (digital)
    float thrDb = 0.f;       // Threshold (analog, -32..0) / Clip level (digital, -24..0)
    float outDb = 0.f;       // Output
    int   type = Classic;    // solo digital
    float saturator = 0.f;   // solo digital, 0..100 %
    bool  ceilOn = false;    // solo digital
    float ceilDb = 0.f;      // solo digital
};

// ---------------- Analog ----------------
// u = |x| / T,  salida = T * v(u).  Lineal (ganancia 1) por debajo de u = 0.6.
// Puntos medidos sobre una rampa de seno y suavizados; v tiende a 1 (ceiling = threshold).
struct AnalogCurve
{
    static constexpr int N = 4096; static constexpr float UMAX = 64.f;
    float lutP[N + 2], lutN[N + 2];
    AnalogCurve()
    {
        static const float kU[]  = {0.6f,0.7f,0.8f,0.9f,1.f,1.2f,1.4f,1.7f,2.f,2.5f,3.f,4.f,5.f,6.5f,8.f,10.f,13.f,17.f,23.f,32.f,45.f,64.f};
        static const float kVp[] = {0.6001f,0.6988f,0.7837f,0.8359f,0.8703f,0.9057f,0.9267f,0.9453f,0.9565f,0.9677f,0.9747f,0.9826f,0.9848f,0.9883f,0.9907f,0.9932f,0.9949f,0.9960f,0.9972f,0.9980f,0.9980f,0.9980f};
        static const float kVn[] = {0.5999f,0.6978f,0.7762f,0.8244f,0.8581f,0.8941f,0.9164f,0.9367f,0.9491f,0.9619f,0.9699f,0.9789f,0.9819f,0.9861f,0.9889f,0.9918f,0.9938f,0.9952f,0.9966f,0.9976f,0.9976f,0.9976f};
        const int K = (int) (sizeof (kU) / sizeof (float));
        auto eval = [&] (const float* kv, float u)
        {
            if (u <= 0.6f) return u;
            if (u >= kU[K - 1]) return kv[K - 1];
            int i = 0; while (u > kU[i + 1]) ++i;
            const float t = (std::log (u) - std::log (kU[i])) / (std::log (kU[i + 1]) - std::log (kU[i]));   // interpolacion lineal en log(u)
            return kv[i] + (kv[i + 1] - kv[i]) * t;
        };
        for (int i = 0; i <= N + 1; ++i)
        { const float w = (float) i / N, u = w * w * UMAX; lutP[i] = eval (kVp, u); lutN[i] = eval (kVn, u); }   // rejilla con raiz: mas fina cerca de 0
    }
    float v (float u, bool positive) const
    {
        if (u <= 0.6f) return u;   // lineal exacto por debajo de 0.6 (sin ruido de interpolacion)
        if (u >= UMAX) return positive ? lutP[N] : lutN[N];
        const float w = std::sqrt (u / UMAX) * N; const int i = (int) w; const float f = w - (float) i; const float* l = positive ? lutP : lutN;
        return l[i] + (l[i + 1] - l[i]) * f;
    }
};

// ---------------- Digital ----------------
// u = |x| / clipLevel.  Todas las formas son: lineal hasta un codo, y desde el codo hasta u = 1 una parabola en dB que llega a 1 con pendiente 0.
// Pro: pre-ganancia G = K = 0.1205 dB por cada 1 % de Saturator, codo K dB por debajo del techo (parte alta comprimida a la mitad).
// Classic: parametros (G, K, p) medidos a 0, 25, 50, 75 y 99 % e interpolados.
struct Shape { float G, K, p; };
inline float shapeEval (float u, const Shape& s)
{
    if (u >= 1.f) return 1.f;
    if (u <= 0.f) return 0.f;
    const float x = u * dbToLin (s.G), xdb = linToDb (x);
    if (xdb <= -s.K) return x;
    const float t = std::min (1.f, (xdb + s.K) / (s.G + s.K)), o = 1.f - std::pow (1.f - t, s.p);
    return dbToLin (-s.K * (1.f - o));
}
inline Shape shapeFor (int type, float sat)
{
    const float s = std::clamp (sat, 0.f, 100.f);
    if (type == Pro) { const float K = std::max (0.05f, 0.1205f * s); return { K, K, 2.f }; }
    static const float xs[] = { 0.f, 25.f, 50.f, 75.f, 99.f };
    static const Shape ys[] = { { 0.f, 2.6f, 1.f }, { 0.181f, 2.624f, 1.144f }, { 0.684f, 2.366f, 1.443f }, { 2.622f, 5.166f, 1.508f }, { 7.461f, 4.865f, 1.684f } };
    int i = 0; while (i < 3 && s > xs[i + 1]) ++i;
    const float t = std::clamp ((s - xs[i]) / (xs[i + 1] - xs[i]), 0.f, 1.f);
    return { ys[i].G + (ys[i + 1].G - ys[i].G) * t, ys[i].K + (ys[i + 1].K - ys[i].K) * t, ys[i].p + (ys[i + 1].p - ys[i].p) * t };
}
struct DigitalCurve
{
    static constexpr int N = 2048; float lut[N + 2]; bool hard = true;
    void build (int type, float sat)
    {
        hard = (type == Hard);
        if (hard) return;
        const Shape s = shapeFor (type, sat);
        for (int i = 0; i <= N + 1; ++i) lut[i] = shapeEval ((float) i / N, s);
    }
    float v (float u) const
    {
        if (u >= 1.f) return 1.f;
        if (hard) return u;
        const float w = u * N; const int i = (int) w; const float f = w - (float) i; return lut[i] + (lut[i + 1] - lut[i]) * f;
    }
};

// ---------------- Cadena (por muestra, a la frecuencia sobremuestreada) ----------------
struct Clipper
{
    AnalogCurve analog; DigitalCurve digital; int lastType = -1; float lastSat = -1.f;
    float inG = 1.f, thr = 1.f, outG = 1.f, ceil = 1e9f; int mode = Analog; bool ceilOn = false;
    void update (const Params& p)
    {
        mode = p.mode; inG = dbToLin (p.inDb); thr = dbToLin (p.thrDb); outG = dbToLin (p.outDb); ceilOn = p.ceilOn && p.mode == Digital; ceil = dbToLin (p.ceilDb);
        if (p.mode == Digital && (p.type != lastType || p.saturator != lastSat)) { digital.build (p.type, p.saturator); lastType = p.type; lastSat = p.saturator; }
    }
    float process (float x) const { float g = 1.f; return process (x, g); }
    // grMax: mayor reduccion (cociente entrada/salida de la curva, sin contar Output) vista hasta ahora; sirve para el medidor GR sin desfase
    float process (float x, float& grMax) const
    {
        const float a = std::abs (x) * inG, u = a / thr;
        float y;
        if (mode == Analog) y = thr * analog.v (u, x >= 0.f) * (x < 0.f ? -1.f : 1.f);
        else            y = thr * digital.v (u) * (x < 0.f ? -1.f : 1.f);
        if (a > 1e-3f) grMax = std::max (grMax, a / std::max (std::abs (y), 1e-9f));
        y *= outG;
        if (ceilOn) y = std::clamp (y, -ceil, ceil);
        return y;
    }
};
}
