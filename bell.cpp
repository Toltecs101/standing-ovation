// Standing Ovation, shot 03. Metric model units with a dome radius of 1.
// Embree 4 single-ray C ABI. These declarations allow builds on systems
// that have the runtime library but lack its development headers.
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <chrono>
using namespace std;
struct alignas(16) Ray {
    float ox, oy, oz, mn, dx, dy, dz, time, mx;
    unsigned mask, id, flags;
    float nx, ny, nz, u, v;
    unsigned prim, geom, inst, reserved[32];
};
extern "C" {
void *rtcNewDevice(const char *);
void *rtcNewScene(void *);
void *rtcNewGeometry(void *, int);
void *rtcSetNewGeometryBuffer(void *, int, unsigned, int, size_t, size_t);
unsigned rtcAttachGeometry(void *, void *);
void rtcSetGeometryTimeStepCount(void *, unsigned);
void rtcCommitGeometry(void *);
void rtcCommitScene(void *);
void rtcReleaseGeometry(void *);
void rtcReleaseScene(void *);
void rtcIntersect1(void *, Ray *, void *);
void rtcOccluded1(void *, Ray *, void *);
void rtcSetSceneBuildQuality(void *, int);
}
namespace Shot {
constexpr float pi = M_PI, tau = pi * 2;
float sq(float s) { return s * s; }
float sat(float a) { return max(0.f, min(1.f, a)); }
float smooth(float x) {
    x = sat(x);
    return x * x * (3 - 2 * x);
}
float sm(float a, float b, float x) { return smooth((x - a) / (b - a)); }
struct V {
    float x = 0, y = 0, z = 0;
    V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
    V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
    V operator-() const { return {-x, -y, -z}; }
    V operator*(V b) const { return {x * b.x, y * b.y, z * b.z}; }
    V operator*(float b) const { return {x * b, y * b, z * b}; }
    V operator/(float b) const { return *this * (1 / b); }
};
constexpr V X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1}, ZERO{}, W{1, 1, 1};
float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float mag(V a) { return sqrtf(dot(a, a)); }
V unit(V v) { return v * (1.f / sqrtf(1e-25f + dot(v, v))); }
V mix(V a, V b, float u) { return a + (b - a) * u; }
V rot(V a, float t) { return {a.x * cosf(t) - a.y * sinf(t), a.x * sinf(t) + a.y * cosf(t), a.z}; }
float hash(unsigned x) {
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    x ^= x >> 16;
    return x * 2.3283064e-10f;
}
float noise(float x, float y) {
    int i = floorf(x), j = floorf(y);
    unsigned k = i + j * 653u;
    float a = smooth(x - i), b = smooth(y - j);
    return (hash(k) * (1 - a) + hash(k + 1) * a) * (1 - b) +
           (hash(k + 653) * (1 - a) + hash(k + 654) * a) * b;
}
int FR;
float t, hit, shake, open, look;
void *device, *scene;
enum Material {
    DOME,
    BRASS,
    GOLD,
    GUN,
    IRON,
    LACQUER,
    DARK,
    WHITE,
    EYE,
    LID,
    BULB,
    RED,
    VAULT,
    GOLDWIRE
};
struct Face {
    V n1, n2, n3;
    int m;
};
vector<Face> faces;
vector<V> pos;
void tri(V a, V b, V c, int m, V n1 = {}, V n2 = {}, V n3 = {}) {
    if (dot(n1, n1) < .001f)
        n1 = n2 = n3 = unit(cross(b - a, c - a));
    pos.push_back(a);
    pos.push_back(b);
    pos.push_back(c);
    faces.push_back({n1, n2, n3, m});
}
void quad(V a, V b, V c, V d, int m, V n1 = {}, V n2 = {}, V n3 = {}, V n4 = {}) {
    tri(a, b, c, m, n1, n2, n3);
    tri(c, d, a, m, n3, n4, n1);
}
template <class F> void skin(int M, int N, F f, int mat) {
    vector<V> p((M + 1) * (N + 1)), n(p.size());
    for (int i = 0; i <= M; i++)
        for (int j = 0; j <= N; j++)
            p[i * (N + 1) + j] = f(float(i) / M, float(j) / N);
    for (int i = 0; i <= M; i++)
        for (int j = 0; j <= N; j++) {
            int k = i * (N + 1) + j;
            V du = p[k + (i < M ? N + 1 : 0)] - p[k - (i > 0 ? N + 1 : 0)],
              dv = p[k + (j < N)] - p[k - (j > 0)];
            n[k] = unit(cross(du, dv));
        }
    for (int i = 0; i < M; i++)
        for (int j = 0; j < N; j++) {
            int a = i * (N + 1) + j, b = a + N + 1;
            quad(p[a], p[b], p[b + 1], p[a + 1], mat, n[a], n[b], n[b + 1], n[a + 1]);
        }
}
void rod(V a, V b, float r, int m, float r1 = -1, int slices = 16, bool caps = true) {
    if (r1 < 0)
        r1 = r;
    V d = unit(b - a), u = unit(cross(d, fabsf(d.y) < .95 ? Y : Z)), v = cross(u, d);
    V fix = d * ((r - r1) / mag(b - a));
    for (int i = 0; i < slices; i++) {
        float x = tau * i / slices, y = tau * (i + 1) / slices;
        V h = u * cosf(x) + v * sinf(x), k = u * cosf(y) + v * sinf(y), n1 = unit(h + fix),
          n2 = unit(k + fix);
        quad(a + h * r, a + k * r, b + k * r1, b + h * r1, m, n1, n2, n2, n1);
        if (caps) {
            tri(a, a + h * r, a + k * r, m);
            tri(b, b + k * r1, b + h * r1, m);
        }
    }
}
void ball(V p, V s, int m, int steps = 16) {
    skin(
        steps, steps / 2,
        [&](float u, float v) {
            float l = (v - .50002f) * pi;
            return p + V{cosf(l) * cosf(tau * u), sinf(l), cosf(l) * sinf(tau * u)} * s;
        },
        m);
}
void orb(V p, float s, int m, int l = 16) { ball(p, W * s, m, l); }
void hoop(V p, float R, float r, int m, int steps = 72, bool vertical = false, float ph = 0,
          float turn = tau) {
    skin(
        steps, 10,
        [&](float u, float v) {
            float t = ph + turn * u;
            return p + (X * cosf(t) + (vertical ? Y : Z) * sinf(t)) * (R + r * cosf(tau * v)) +
                   (vertical ? Z : Y) * (r * sinf(tau * v));
        },
        m);
}
void gear(V p, float R, float thick, int teeth, int spokes, float a, int mat) {
    float b = R * .76f;
    V f = Z * (thick * .5f);
    for (int i = 0; i < teeth * 6; i++) {
        auto edge = [&](int k, bool outer) {
            float ang = tau * (k / 6 + (float[]){0, .19f, .245f, .29f, .52f, .58f}[k % 6]) / teeth;
            float r = outer ? R + (float[]){-1, -1, .8, 1, 1, .7}[k % 6] * (1.7f * R / teeth) : b;
            return rot(X * r, a + ang);
        };
        V h = p + edge(i, true), k = p + edge(i + 1, true), l = p + edge(i + 1, false),
          n = p + edge(i, false);
        quad(h - f, k - f, k + f, h + f, mat);
        quad(n - f, l - f, l + f, n + f, mat);
        quad(h - f, k - f, l - f, n - f, mat);
        quad(h + f, k + f, l + f, n + f, mat);
    }
    for (int i = 0; i < spokes; i++) {
        V w = rot(X, a + tau * i / spokes);
        rod(p + w * (.13f * R), p + w * (b + .023f), R * .09f, mat, R * .041f, 7);
        orb(p + w * (R * .855f) + f, R * .031f, GOLD, 8);
    }
    hoop(p + f, R * .8f, R * .015f, GOLD, teeth * 2, true);
    rod(p - f * 2, p + f * 1.8f, R * .232f, mat, -1, 36);
    rod(p + f * 1.8f, p + f * 2.2f, R * .232f, mat, R * .19f, 36);
    rod(p - Z * .7f, p + f * 2.5f, R * .117f, GUN, -1, 16);
    rod(p + f * 2.5f, p + f * 2.66f, R * .11f, GOLD, -1, 6);
}
constexpr V eyeCtr{0, .192f, .936f};
float rz(float x, float y) { return sqrtf(max(.0001f, .232f * .232f - x * x - y * y)); }
float shape(float x) { return .102f * (1.f - sq(x / .215f)); }
void eye() {
    // Main cornea. Hand-planished lids travel along the same spherical surface.
    orb(eyeCtr, .232f, EYE, 112);
    for (int s : {-1, 1}) {
        auto lid = [&](float u, float v) {
            float x = (u - .5f) * .43f;
            float a = shape(x) * (s == 1 ? (open * 1.48f - .57f) : (-.57f - .22f * open));
            float b = s * sqrtf(.232f * .232f - x * x);
            float y = a + (b - a) * v;
            return eyeCtr + V{x, y, rz(x, y) + .005f + .009f * v};
        };
        skin(112, 12, lid, LID);
        for (int l = 0; l < 3; l++) {
            float q = l * 0.085f;
            V a = lid(0, q);
            for (int k = 1; k <= 60; k++) {
                V b = lid(k / 60.f, q);
                rod(a, b, l == 0 ? .007f : .003f, l == 1 ? IRON : GOLD, -1, 8, false);
                a = b;
            }
        }
    }
    for (int j = 0; j < 72; j++) {
        float v = tau * j / 72.f;
        V h = {cosf(v), sinf(v), 0};
        float len = .29f + .095f * (j % 2) + .055f * (j % 3 == 0) + .04f * hash(j + 707);
        if (h.y < 0)
            len = min(len, .378f / (-h.y));
        auto ray = [&](float a) {
            V p = eyeCtr + h * a;
            p.z = sqrtf(max(.01f, 1.028f * 1.028f - p.x * p.x - sq(p.y + .029f))) + .013f;
            return p;
        };
        V s = ray(.212f), e = ray(len), c = ray((len + .212f) * .5f);
        rod(s, c, .0135f, GOLD, .010f, 7);
        rod(c, e, .010f, GOLD, .0003f, 7);
        orb(ray(.239f), .010f, BRASS, 8);
    }
    hoop(eyeCtr + Z * .089f, .214f, .015f, GOLD, 96, true);
    hoop(eyeCtr + Z * .084f, .231f, .006f, IRON, 96, true);
}
bool shutter = false;
constexpr V pivot{1.358f, -.665f, .716f};
V striker[3];
vector<Face> other[2];
void model(float hammerTime, int slot) {
    pos.clear();
    faces.clear();
    float speed = t + .1f * hit;
    for (int k = 0; k < 3; k++)
        speed +=
            .32 * sm(.78f + (float[]){0, 1.24f, 2.42f}[k], 1.0f + (float[]){0, 1.24f, 2.42f}[k], t);
    V mid{-.19f, -.005f, 0};
    auto drum = [&](float y, float h, float r, float R, int m) { rod(Y * y, Y * h, r, m, R, 152); };
    // Main cast and chased brass body, lathed in strips
    skin(
        208, 67,
        [](float u, float v) {
            float a = tau * u, b = 1.52f * v - .013f;
            return V{sinf(a) * cosf(b) * 1.029f, .976f * sinf(b) - .029f,
                     cosf(a) * cosf(b) * 1.029f};
        },
        DOME);
    drum(-.19f, -.041f, 1.071f, 1.029f, DOME);
    for (int k = 0; k < 5; k++)
        hoop(Y * (-.171f + .032f * k), 1.071f - .0093f * k, k == 0 ? .017f : .006f,
             k == 2 ? GUN : GOLD, 152);
    drum(-.250f, -.19f, 1.098f, 1.071f, BRASS);
    drum(-.276f, -.250f, 1.095f, 1.098f, GUN);
    hoop(Y * (-.238f), 1.092f, .019f, GOLD, 160);
    for (int k = 0; k < 128; k++) {
        float a = tau * k / 128;
        orb(V{sinf(a) * 1.074f, -.20f, cosf(a) * 1.074f}, .012f, GOLD, 8);
    }
    for (float v : {.61f, .627f, .72f, .735f, .789f, .827f})
        hoop(Y * v, 1.029f * sqrtf(1 - sq((v + .029f) / .976f)), .008f,
             (v == .72f || v == .61f) ? GUN : GOLD, 144);
    eye();
    // Crown and fluted mounting nut
    drum(.84f, .93f, .441f, .26f, GUN);
    hoop(Y * .858f, .407f, .02f, GOLD);
    drum(.925f, .959f, .255f, .228f, GOLD);
    hoop(Y * .931f, .26f, .019f, BRASS);
    drum(.957f, 1.002f, .154f, .128f, GUN);
    ball(Y * 1.058f, {.185f, .095f, .185f}, BRASS, 56);
    hoop(Y * 1.095f, .166f, .012f, GOLD);
    for (int i = 0; i < 52; i++) {
        V h = rot(X, tau * i / 52);
        V l = V{h.x, 0, h.y};
        rod(l * .180f + Y * 1.078f, l * .17f + Y * 1.023f, .006f, GOLD, -1, 6);
    }
    orb(Y * 1.16f, .066f, GOLD, 28);
    // Ebonised pedestal
    drum(-.62f, -.26f, .705f, .677f, GUN);
    drum(-.82f, -.59f, 1.31f, 1.22f, LACQUER);
    drum(-.912f, -.82f, 1.32f, 1.312f, BRASS);
    drum(-1.22f, -.91f, 1.45f, 1.326f, LACQUER);
    hoop(Y * (-.611f), 1.232f, .029f, GOLD, 160);
    for (float x : {-.816f, -.844f, -.91f})
        hoop(Y * x, 1.317f, .011f, GOLD, 160);
    for (int k = 0; k < 32; k++) {
        float v = tau * k / 32;
        orb(V{1.32f * sinf(v), -.877f, 1.32f * cosf(v)}, .026f, GOLD, 10);
    }
    // Driven escapement and striking head
    gear({1.32f, -.68f, .52f}, .526f, .096f, 32, 7, -speed, BRASS);
    gear({1.99f, -.298f, .517f}, .246f, .102f, 15, 4, speed * 32 / 15, GUN);
    gear({1.969f, .618f, -.133f}, .782f, .13f, 44, 7, speed * .51f, BRASS);
    gear({1.347f, 1.015f, -.62f}, .473f, .09f, 21, 6, -speed * .9f, GUN);
    gear({-1.609f, -.15f, -.41f}, .766f, .12f, 42, 7, -speed * .5f, BRASS);
    gear({-1.48f, .744f, -.42f}, .183f, .088f, 13, 5, speed * 1.73f, GUN);
    gear({-.979f, -.763f, 1.165f}, .432f, .084f, 26, 6, speed * .81f, GUN);
    gear({-1.58f, -.512f, 1.144f}, .231f, .09f, 14, 5, -speed * 1.54f, GOLD);

    float pull = 0;
    for (float at : {.9166667f, 2.125f, 3.333333f}) {
        float a = hammerTime - at;
        pull += (a < 0 ? .38f * sm(-.75f, -.096f, a) - .38f * sm(-.119f, 0, a)
                       : -.627f * (1 - sm(0, .145f, a)) + .125f * expf(-7 * a) * sinf(42 * a));
        if (a < 0)
            pull -= .627f * sm(-.126f, 0, a);
    }
    V end = striker[slot] = pivot + rot({.05f, .768f, 0}, -pull);
    rod(pivot - Z * .07f, pivot + Z * .103f, .117f, GUN, -1, 36);
    rod(pivot + Z * .09f, pivot + Z * .143f, .081f, BRASS, .07f, 6);
    rod(pivot, end, .039f, GOLD, .02f, 24);
    rod(mix(pivot, end, .086f), mix(pivot, end, .427f), .052f, GUN, .038f, 24);
    rod(mix(pivot, end, .74f), mix(pivot, end, .86f), .036f, GUN, .048f, 24);
    orb(end, .161f, GUN, 44);
    hoop(end, .16f, .008f, GOLD, 48);
    hoop(end - Y * .021f, .158f, .005f, GOLD, 48);
    // Cast shadow stage, dark machinery, glowing foot lights
    quad({-20, -1.22f, -20}, {20, -1.22f, -20}, {20, -1.22f, 20}, {-20, -1.22f, 20}, IRON);
    for (int j = -16; j <= 16; j++) {
        float x = .33f * j;
        rod({x, -2, -3.6f}, {x, 4, -3.6f}, .255f, RED);
        if (j % 2 == 0) {
            float y = .21f + 1.13f * hash(j + 25);
            rod({x, -1.5f, -2.389f}, {x, y, -2.389f}, .048f, GUN);
            orb({x, y, -2.389f}, .039f + hash(j + 67) * .049f, BULB);
            orb({x, y + 1, -2.389f}, .034f, BULB);
        }
    }
    for (int j = -9; j <= 10; j++) {
        float x = .34f * j;
        if (abs(x) < 1)
            continue;
        rod({x, -1, -1.25f}, {x + .1f, 2.23f, -1.25f}, .018f, BRASS);
        orb({x + .07f, .92f, -1.25f}, .035f, GOLD);
    }
}
void build() {
    scene = rtcNewScene(device);
    rtcSetSceneBuildQuality(scene, 0);
    void *g = rtcNewGeometry(device, 0);
    // Striker motion samples at shutter open, midpoint and close.
    // The other mechanisms retain the precise pose at the current frame.
    shutter = false;
    for (int f : {22, 51, 80})
        if (FR >= f - 2 && FR <= f + 3)
            shutter = true;
    if (shutter)
        rtcSetGeometryTimeStepCount(g, 3);
    for (int slot : {0, 2, 1}) {
        if (!shutter && slot != 1)
            continue;
        model(t + (slot - 1) * (.25f / 24.f), slot);
        if (slot != 1)
            other[slot / 2] = faces;
        void *v = rtcSetNewGeometryBuffer(g, 1, shutter ? slot : 0, 0x9003, 12, pos.size());
        memcpy(v, pos.data(), pos.size() * 12);
    }
    auto idx = (uint32_t *)rtcSetNewGeometryBuffer(g, 0, 0, 0x5003, 12, faces.size());
    for (size_t k = 0; k < pos.size(); k++)
        idx[k] = k;
    rtcCommitGeometry(g);
    rtcAttachGeometry(scene, g);
    rtcReleaseGeometry(g);
    rtcCommitScene(scene);
}
// Tiled patina map. The different frequency bands drive metal loss,
// scratch normal, polish and tarnish independently.
struct Metal {
    float age, x, y, speck;
};
constexpr int S = 2048;
Metal patina[S * S];
void initPatina() {
#pragma omp parallel for
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            float u = float(x) / S, v = float(y) / S;
            float grain = noise(u * 1997, v * 1997);
            float a = noise(u * 7, v * 7) * .28f + noise(u * 13, v * 13) * .12f +
                      noise(u * 37, v * 37) * .15f + noise(u * 73, v * 73) * .10f +
                      noise(u * 178, v * 178) * .10f + noise(u * 414, v * 414) * .1f +
                      noise(u * 891, v * 891) * .09f + grain * .06f;
            float b = noise(u * 22, v * 1685) * .68f + noise(u * 182, v * 1708) * .32f;
            float c = sm(.66f, .93f, b);
            int k = y * S + x;
            patina[k] = {a + c * .083f, hash(k) - .5f, hash(k + 29832103) - .5f + 1.1f * c, grain};
        }
    for (int i = 0; i < 6300; i++) {
        float x = hash(19 * i) * S, y = hash(21 * i) * S;
        float th = hash(i + 75) * tau;
        float sx = cosf(th), sy = sinf(th);
        int steps = int(4 + 300 * powf(hash(i + 3705), 6.f));
        for (int j = 0; j < steps; j++) {
            int k = (int(y) & (S - 1)) * S + (int(x) & (S - 1));
            float a = hash(i * 3 + j);
            patina[k].x += a * sy * 1.4f;
            patina[k].y -= a * sx * 1.4f;
            patina[k].age += .09f * a;
            x += sx;
            y += sy;
            sx += .0014f * (hash(i) - .5f);
        }
    }
}
Metal texture(float u, float v) {
    float x = (u + .819f) * 1173.f + 4096.f, y = (v + .219f) * 1173.f + 4096.f;
    int i = int(x), j = int(y);
    float a = x - i, b = y - j;
    int u1 = i & (S - 1), u2 = (i + 1) & (S - 1), v1 = (j & (S - 1)) * S,
        v2 = ((j + 1) & (S - 1)) * S;
    Metal p = patina[u1 + v1], q = patina[u2 + v1], r = patina[u1 + v2], s = patina[u2 + v2];
#define FIELD(k) ((1 - a) * ((1 - b) * p.k + b * r.k) + a * ((1 - b) * q.k + b * s.k))
    return {FIELD(age), FIELD(x), FIELD(y), FIELD(speck)};
#undef FIELD
}
V raytrace(V o, V d, float &depth, unsigned px, float phase) {
    Ray r{o.x, o.y, o.z, .0001f, d.x, d.y, d.z, 0, 1.e4f, ~0u, 0, 0};
    r.time = phase;
    r.geom = ~0u;
    rtcIntersect1(scene, &r, nullptr);
    depth = r.mx;
    if (r.geom == ~0u)
        return {.002f, .003f, .004f};
    Face h = faces[r.prim];
    if (shutter) {
        const auto &j = other[phase > .5f][r.prim];
        float f = fabsf(phase * 2.f - 1.f);
        h.n1 = mix(h.n1, j.n1, f);
        h.n2 = mix(h.n2, j.n2, f);
        h.n3 = mix(h.n3, j.n3, f);
    }
    V p = o + d * r.mx;
    V n = unit(h.n1 + (h.n2 - h.n1) * r.u + (h.n3 - h.n1) * r.v);
    if (dot(n, d) > 0)
        n = -n;
    V nn = n;
    if (h.m == BULB)
        return V{6.3f, 2.6f, .48f};
    float u = p.x + .378f * p.z, v = p.y + .259f * p.z;
    if (h.m == DOME) {
        u = atan2f(p.x, p.z) * .664f;
        v = asinf(min(.999f, (p.y + .029f) / .976f));
    }
    Metal g = texture(u, v);
    const V brass = {.574f, .302f, .083f}, gold = {.884f, .566f, .189f},
            steel = {.24f, .21f, .176f};
    V base = brass;
    float rough = .16f, met = .95f;
    float rust = sm(.545f, .708f, g.age);
    float tarnish = sm(.37f, .66f, g.age);
    float bump = .071f + rust * .26f + tarnish * .093f;
    float cavity = 1;
    switch (h.m) {
    case DOME: {
        base = {.625f, .361f, .114f};
        rough = .19f;

        float l = sqrtf(p.x * p.x + sq(p.y - .192f));
        cavity = .37f + .63f * sm(.21f, .344f, l);
        if (p.y > .61f && p.y < .73f) {
            float s = .666f + .026f * sinf(u * 63.f);
            if (fabsf(p.y - s) < .006f || fabsf(p.y + s - 1.332f) < .005f)
                base = base * .16f;
        }
        break;
    }
    case GOLD:
        base = gold;
        rough = .118f;
        bump *= .67f;
        rust *= .66f;
        break;
    case GUN:
        base = steel;
        rough = .135f;
        break;
    case IRON:
        base = {.083f, .088f, .097f};
        rough = .29f;
        break;
    case LACQUER:
        base = {.045f, .011f, .006f};
        rough = .149f;
        met = .46f;
        break;
    case RED:
        base = {.213f, .019f, .009f};
        rough = .61f;
        met = 0;
        break;
    case LID: {
        base = {.373f, .192f, .064f};
        rough = .233f;
        float x = p.x;
        float l = (p.y - eyeCtr.y) / max(.006f, shape(x));
        if (fabsf(cosf(l * 51.f)) < .17f)
            base = base * .5f;
        break;
    }
    case EYE: {
        met = 0;
        rough = .035f;
        rust = tarnish = 0;
        bump = .0025f;
        V w = p - eyeCtr;
        float ix = w.x - look, iy = w.y - .004f - .006f * sinf(2 * t);
        float a = atan2f(ix, iy), rad = sqrtf(ix * ix + iy * iy);
        float ir = rad / .089f;
        base = {.541f, .412f, .298f};
        float vein = fabsf(sinf(a * 31 + rad * 73 + noise(w.x * 61, w.y * 61) * 5 +
                                .4f * noise(w.x * 281, w.y * 281)));
        base = mix(base, base * V{.88f, .42f, .25f}, sm(.18f, .0f, vein));
        base = base * (.59f + .41f * noise(a * 5, rad * 79));
        if (ir < 1) {
            float warped = a + .016f * noise(a * 35, ir * 5) + .013f * sinf(ir * 16.f) +
                           .004f * noise(a * 131, ir * 7);
            float k = .21f + .44f * noise(warped * 69, ir * 5) + .33f * noise(warped * 23, ir * 3) +
                      .13f * sinf(warped * 208 + ir);
            k += .13f * noise(warped * 54, ir * 31) -
                 .20f * sm(.44f, .72f, noise(warped * 18, ir * 7));
            k *= 1.05f - .76f * sm(.64f, .41f, ir + .06f * noise(warped * 37, ir * 6));
            k *= .03f + .97f * sm(1, .82f, ir);
            base = V{.473f, .201f, .042f} * k * k;
            float pupil = .414f + .129f * sm(3.30f, 3.94f, t);
            if (ir < pupil)
                base = {.003f, .0015f, .0011f};
        }
        cavity = (1.f - .64f * sm(.019f, .09f, fabsf(w.y))) *
                 (1.f - .81f * sm(.105f, .209f, fabsf(w.x)));
        break;
    }
    }
    base = mix(base * (1.18f - .81f * tarnish), V{.046f, .091f, .079f} * (.4f + g.speck), rust);
    rough += .31f * rust + .097f * tarnish;
    n = unit(n + V{g.x, g.y, (g.x - g.y) * .48f} * bump);
    V f = d - n * (2 * dot(n, d));
    V key = unit({-.76f, .88f, .66f}), rim = unit({-.84f, .92f, -.58f}),
      bounce = unit({1.08f, .3f, .285f});
    float ndv = sat(-dot(n, d));
    float facing = sat(dot(n, key)), rimming = sat(dot(n, rim)), back = sat(dot(n, bounce));
    float occ = 1;
    if (facing > .01f) {
        V o2 = p + nn * .001f;
        Ray s{o2.x, o2.y, o2.z, .00001f, key.x, key.y, key.z, 0, 3.f, ~0u, 0, 0};
        s.time = phase;
        rtcOccluded1(scene, &s, nullptr);
        if (s.mx < 0)
            occ = .16f;
    }
    const V cool{.58f, .808f, 1.052f}, warm{1, .484f, .139f}, ivory{1, .863f, .69f};
    V hemi = V{.011f, .017f, .024f} + cool * (sat(n.y) * .054f);
    V diffuse =
        hemi + ivory * (facing * occ * .94f) + warm * (.36f * back) + cool * (rimming * .69f);
    float fr = sq(sq(1 - ndv)) * (1 - ndv);
    V F0 = mix(W * (h.m == EYE ? .023f : .045f), base, met);
    V fres = mix(F0, W, fr);
    V spec =
        V{.006f, .008f, .010f} + (p.y < -.26f ? V{.019f, .011f, .004f} : cool * .034f) * sat(f.y);
    // Distant daylight skylight and two banks of amber dressing bulbs
    auto spot = [&](V light, float width, float intensity) {
        float wid = width + rough * .71f;
        float k = max(0.f, 1 - dot(f, light)) * 2 / sq(wid);
        return intensity * sq(width / wid) / sq(1 + k);
    };
    spec = spec + ivory * (occ * spot(key, .23f, 8)) + cool * spot(rim, .34f, 5.6f) +
           warm * spot(bounce, .19f, 5.6f);
    spec = spec + cool * spot(unit({-.154f, .19f, -.97f}), .13f, 1.1f);
    spec = spec + warm * spot(unit({-.70f, -.36f, .43f}), .081f, 4.2f);
    spec = spec + warm * spot(unit({.55f, -.51f, .53f}), .11f, 2.5f);
    float window = sm(.72f + rough, .64f - rough, fabsf(f.y - .49f)) *
                   sm(.152f + rough, .105f - rough, fabsf(f.x + .432f));
    if (f.z > 0)
        spec = spec + cool * (window * occ * .849f / (.19f + rough));
    // Black flags and distressed edges
    if (h.m == RED) {
        diffuse = diffuse * .19f;
        spec = spec * .37f;
    }
    // Warm radiance from near-field objects, and geometric occlusion.
    // Reflective rays are bent by the local patina, not a screen-space overlay.
    float shadow = 1.f;
    if (h.m != RED) {
        V start = p + nn * .0012f;
        Ray b{start.x, start.y, start.z, .0001f, f.x, f.y, f.z, 0, 3.f, ~0u, 0, 0};
        b.geom = ~0u;
        b.time = phase;
        rtcIntersect1(scene, &b, nullptr);
        if (b.geom != ~0u && dot(nn, f) > .0f) {
            Face g2 = faces[b.prim];
            V an = unit(g2.n1 * (1 - b.u - b.v) + g2.n2 * b.u + g2.n3 * b.v);
            if (dot(an, f) > 0)
                an = -an;
            V fill = (g2.m == GOLD || g2.m == BRASS || g2.m == DOME) ? gold : steel * .31f;
            if (g2.m == RED)
                fill = V{.059f, .004f, .002f};
            V sec = fill * (.016f + .21f * sat(dot(an, key)) + .082f * sat(dot(an, bounce)));
            if (g2.m == BULB)
                sec = V{4, 1.7f, .69f};
            spec = mix(spec, sec, (h.m == EYE ? .83f : .74f) * (1.f - .5f * rough));
            shadow = .66f + .34f * sm(.0f, .08f, b.mx);
        }
        V aoD = unit(nn + V{hash(px) * 2 - 1, hash(px + 3267u) * 2 - 1, hash(px + 80071u) * 2 - 1});
        if (dot(aoD, nn) > .0f) {
            Ray a{start.x, start.y, start.z, .0001f, aoD.x, aoD.y, aoD.z, 0, .26f, ~0u, 0, 0};
            a.geom = ~0u;
            a.time = phase;
            rtcIntersect1(scene, &a, nullptr);
            if (a.geom != ~0u)
                shadow *= .50f + .50f * sm(0, .225f, a.mx);
        }
    }
    float ao = .44f + .56f * sm(-1.28f, -.33f, p.y);
    float flicker = .973f + .026f * sinf(t * 13.f) + .019f * cosf(t * 20.f) + hit * .34f;
    if (h.m == EYE) {
        diffuse = diffuse * 1.6f;
        spec = spec * 1.72f;
        spec = spec + ivory * spot(unit({-.386f, .285f, 1.f}), .047f, 87.f) +
               warm * spot(unit({.35f, .12f, .8f}), .04f, 42.f);
        spec = spec + cool * spot(unit({-.183f, .286f, 1.f}), .027f, 47.f);
    }
    return (base * diffuse * (1 - met * .869f) + fres * spec) * (ao * cavity * flicker * shadow);
}
void render(int w, int h) {
    float k = sm(0, 4, t);
    float rush = sm(2.16f, 4.f, t);
    V o = {1.03f - 1.41f * k + .036f * sinf(t * 3), .887f - .58f * k + .019f * cosf(t * 5),
           4.96f - .69f * k - 1.42f * rush};
    V target = {.123f + .28f * sinf(pi * k) - .127f * rush, .089f + .095f * k, .593f + .478f * k};
    target =
        target + V{.012f * sinf(4 * t) + shake * .032f, .014f * cosf(6 * t) + shake * .024f, .01f};
    V fw = unit(target - o);
    float roll = .074f - .126f * k + .007f * sinf(6 * t) + .009f * shake;
    V ex = unit(cross(fw, rot(Y, roll))), ey = cross(ex, fw);
    float focus = dot(V{.36f - .35f * k, .177f, .84f + .323f * sm(1.45f, 2.98f, t)} - o, fw);
    float size = .505f - .143f * k;
    vector<unsigned short> pixels(4 * w * h);
#pragma omp parallel for schedule(dynamic, 8)
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            V d = unit(fw + ex * (size * (2 * x + 1 - w) / w) + ey * (size * (h - 2 * y - 1) / w));
            float depth;
            const unsigned px = x + 2500u * y;
            // Restrict temporal supersampling to the swept head and shaft.
            int spp = 1;
            if (shutter) {
                V p = o + d * ((pivot.z - o.z) / d.z);
                V e = striker[1];
                float sweep = mag(striker[0] - striker[2]);
                V q = mix(pivot, e, sat((p.y - pivot.y) / (e.y - pivot.y)));
                if (mag(p - e) < .25f + sweep || mag(p - q) < .12f + sweep)
                    spp = 11;
            }
            V c = {};
            depth = 0;
            for (int k = 0; k < spp; k++) {
                float z;
                float phase = spp == 1 ? .5f : (k + hash(px + 35701 * k)) / spp;
                c = c + raytrace(o, d, z, px, phase);
                depth += z;
            }
            c = c / float(spp);
            depth /= spp;
            float z = depth * dot(fw, d);
            float blur = min(47.f, abs(1.f / focus - 1.f / z) * (.111f - .056f * rush) * w);
            size_t p = (y * w + x) * 4;
            pixels[p + 0] = sat(c.z * .125f) * 65535;
            pixels[p + 1] = sat(c.y * .125f) * 65535;
            pixels[p + 2] = sat(c.x * .125f) * 65535;
            pixels[p + 3] = blur * 1000;
        }
    fwrite(pixels.data(), 2, pixels.size(), stdout);
    fflush(stdout);
}
void run(int start, int end, int width) {
    device = rtcNewDevice("threads=3");
    initPatina();
    for (FR = start; FR < end; FR++) {
        auto time = chrono::steady_clock::now();
        t = FR / 24.f;
        hit = shake = 0;
        for (float q : {.9166667f, 2.125f, 3.333333f})
            if (t >= q) {
                hit += expf(-12.f * (t - q));
                shake += expf(-9.f * (t - q)) * cosf(112 * (t - q));
            }
        open = .012f + .107f * sm(.916f, 1.14f, t) + .903f * sm(2.125f, 2.41f, t) -
               .175f * sm(2.65f, 3.12f, t) + .25f * sm(3.335f, 3.411f, t);
        look = .072f - .013f * sm(2.3f, 2.427f, t) - .092f * sm(3.312f, 3.437f, t);
        build();
        render(width, width * 9 / 16);
        rtcReleaseScene(scene);
        fprintf(stderr, "bell %03d  %zu triangles  %.2f s\n", FR, faces.size(),
                chrono::duration<double>(chrono::steady_clock::now() - time).count());
    }
}
} // namespace Shot
int main(int argc, char **argv) {
    if (argc != 4)
        return 1;
    Shot::run(atoi(argv[1]), atoi(argv[2]), atoi(argv[3]));
}
