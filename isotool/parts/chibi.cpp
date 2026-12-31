#include "chibi.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace chibi {
static_assert(sizeof(Vertex) == 36 && sizeof(Texture) == 48 && sizeof(Bone) == 104 && sizeof(Motion) == 64 && sizeof(Submesh) == 40 && sizeof(Model) == 88 && sizeof(Header) == 64, "layout");

Mat34 identity() { return {{1,0,0,0, 0,1,0,0, 0,0,1,0}}; }
Mat34 mul(const Mat34& a, const Mat34& b) {
    Mat34 r;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++)
        r.m[i*4+j] = a.m[i*4]*b.m[j] + a.m[i*4+1]*b.m[4+j] + a.m[i*4+2]*b.m[8+j] + (j == 3 ? a.m[i*4+3] : 0);
    return r;
}
Mat34 inverseRigid(const Mat34& a) {
    Mat34 r;
    for (int i = 0; i < 3; i++) { for (int j = 0; j < 3; j++) r.m[i*4+j] = a.m[j*4+i];
        r.m[i*4+3] = -(a.m[i]*a.m[3] + a.m[4+i]*a.m[7] + a.m[8+i]*a.m[11]); }
    return r;
}
Mat34 trs(float x, float y, float z, float yaw, float s) {
    float a = yaw * 0.017453293f, c = cosf(a) * s, n = sinf(a) * s;
    return {{c,-n,0,x, n,c,0,y, 0,0,s,z}};
}
void point(const Mat34& m, const float p[3], float o[3]) {
    float x = p[0], y = p[1], z = p[2];
    for (int i = 0; i < 3; i++) o[i] = m.m[i*4]*x + m.m[i*4+1]*y + m.m[i*4+2]*z + m.m[i*4+3];
}
static Mat34 qt(const float* q, const float* t) {
    float x = q[0], y = q[1], z = q[2], w = q[3];
    return {{1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w), t[0], 2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w), t[1], 2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y), t[2]}};
}

File::~File() { clear(); }
void File::clear() { if (owned) free((void*)d); d = nullptr; size = 0; owned = false; }
bool File::attach(const void* mem, size_t n) {
    clear(); const Header* k = (const Header*)mem;
    if (!mem || n < sizeof(Header) || memcmp(k->magic, "KCHB", 4) || k->version != 1 || k->size > n || k->vertexSize != sizeof(Vertex) || k->nBones > MAX_BONES) return false;
    auto in = [&](uint64_t o, uint64_t c, uint64_t s) { return !(o & 3) && o + c * s <= n; };
    if (!in(k->textures, k->nTextures, sizeof(Texture)) || !in(k->bones, k->nBones, sizeof(Bone)) || !in(k->motions, k->nMotions, sizeof(Motion)) || !in(k->models, k->nModels, sizeof(Model))) return false;
    const uint8_t* b = (const uint8_t*)mem;
    for (uint32_t i = 0; i < k->nMotions; i++) { auto& m = ((const Motion*)(b + k->motions))[i]; if (!m.frames || !in(m.data, (uint64_t)m.frames * k->nBones, 14)) return false; }
    for (uint32_t i = 0; i < k->nModels; i++) { auto& m = ((const Model*)(b + k->models))[i];
        if (!in(m.vertices, m.nVertices, sizeof(Vertex)) || !in(m.indices, m.nIndices, 2) || !in(m.submeshes, m.nSubmeshes, sizeof(Submesh))) return false; }
    d = b; size = n; return true;
}
bool File::load(const char* path) {
    clear(); FILE* f = fopen(path, "rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    void* p = n > 0 ? malloc((size_t)n) : nullptr; bool ok = p && fread(p, 1, (size_t)n, f) == (size_t)n; fclose(f);
    if (!ok || !attach(p, (size_t)n)) { free(p); return false; }
    owned = true; return true;
}
int File::findBone(const char* s) const { for (uint32_t i = 0; i < h().nBones; i++) if (!strcmp(bone(i).name, s)) return (int)i; return -1; }
int File::findMotion(const char* s) const { for (uint32_t i = 0; i < h().nMotions; i++) if (!strcmp(motion(i).name, s)) return (int)i; return -1; }
int File::findMotion(int k) const { for (uint32_t i = 0; i < h().nMotions; i++) if (atoi(motion(i).name) == k) return (int)i; return -1; }
int File::findModel(const char* s) const { for (uint32_t i = 0; i < h().nModels; i++) if (!strcmp(model(i).name, s)) return (int)i; return -1; }

static uint32_t period(const Motion& m, bool loop) { return loop && !(m.flags & CLOSED) ? m.frames : m.frames - 1; }
float duration(const Motion& m, bool loop) { return period(m, loop) / m.fps; }
static void nlerp(const float* a, const float* b, float w, float* o) {
    float d = a[0]*b[0] + a[1]*b[1] + a[2]*b[2] + a[3]*b[3], u = 1 - w, v = d < 0 ? -w : w, l = 0, r[4];
    if (fabsf(d) < 0.95f) {   // far apart: true slerp
        float c = fabsf(d) > 1 ? 1 : fabsf(d), g = acosf(c), s = sinf(g); u = sinf((1-w)*g)/s; v = sinf(w*g)/s * (d < 0 ? -1.f : 1.f);
    }
    for (int i = 0; i < 4; i++) { r[i] = a[i]*u + b[i]*v; l += r[i]*r[i]; }
    l = l > 1e-12f ? 1/sqrtf(l) : 0;
    for (int i = 0; i < 4; i++) o[i] = r[i]*l;
}
void sample(const File& f, int mi, float time, bool loop, Pose& o) {
    int nb = (int)f.h().nBones; o.n = nb;
    if (mi < 0 || mi >= (int)f.h().nMotions) { for (int b = 0; b < nb; b++) { memcpy(o.q[b], f.bone(b).q, 16); memcpy(o.t[b], f.bone(b).t, 12); } return; }
    const Motion& m = f.motion(mi); uint32_t p = period(m, loop); float x = time * m.fps; uint32_t a = 0, b = 0; float w = 0;
    if (p) {
        if (loop) { x = fmodf(x, (float)p); if (x < 0) x += p; } else x = x < 0 ? 0 : x > p ? (float)p : x;
        a = (uint32_t)x; if (a >= p) a = loop ? 0 : p; w = x - floorf(x); b = a + 1; if (b >= m.frames) b = loop ? 0 : a;
        if (!loop && a == p) w = 0;
    }
    const int16_t* A = (const int16_t*)(f.d + m.data) + a * nb * 7; const int16_t* B = (const int16_t*)(f.d + m.data) + b * nb * 7;
    for (int k = 0; k < nb; k++, A += 7, B += 7) {
        float qa[4], qb[4]; for (int i = 0; i < 4; i++) { qa[i] = A[i] / 32767.f; qb[i] = B[i] / 32767.f; }
        nlerp(qa, qb, w, o.q[k]);
        for (int i = 0; i < 3; i++) o.t[k][i] = (A[4+i] + (B[4+i] - A[4+i]) * w) * m.tscale;
    }
}
void blend(const Pose& a, const Pose& b, float w, Pose& o) {
    o.n = a.n;
    for (int k = 0; k < a.n; k++) { nlerp(a.q[k], b.q[k], w, o.q[k]); for (int i = 0; i < 3; i++) o.t[k][i] = a.t[k][i] + (b.t[k][i] - a.t[k][i]) * w; }
}
void rotateLocal(Pose& p, int b, float x, float y, float z) {
    if (b < 0 || b >= p.n) return;
    const float r[3] = {x, y, z};
    for (int a = 0; a < 3; a++) {
        float h = r[a] * 0.0087266463f, c = cosf(h), s = sinf(h); float* q = p.q[b]; float e[3] = {0,0,0}; e[a] = s;
        float n[4] = {q[3]*e[0] + q[0]*c + q[1]*e[2] - q[2]*e[1], q[3]*e[1] + q[1]*c + q[2]*e[0] - q[0]*e[2], q[3]*e[2] + q[2]*c + q[0]*e[1] - q[1]*e[0], q[3]*c - q[0]*e[0] - q[1]*e[1] - q[2]*e[2]};
        memcpy(q, n, 16);
    }
}
static void qmul(const float* a, const float* b, float* o) {
    float r[4] = {a[3]*b[0] + a[0]*b[3] + a[1]*b[2] - a[2]*b[1], a[3]*b[1] + a[1]*b[3] + a[2]*b[0] - a[0]*b[2], a[3]*b[2] + a[2]*b[3] + a[0]*b[1] - a[1]*b[0], a[3]*b[3] - a[0]*b[0] - a[1]*b[1] - a[2]*b[2]};
    memcpy(o, r, 16);
}
static float dot3(const float* a, const float* b) { return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]; }
static void turnTo(const float* a, const float* b, float* q) {   // shortest rotation taking direction a to b
    float l = sqrtf(dot3(a, a) * dot3(b, b)); if (l < 1e-9f) { q[0] = q[1] = q[2] = 0; q[3] = 1; return; }
    q[0] = a[1]*b[2] - a[2]*b[1]; q[1] = a[2]*b[0] - a[0]*b[2]; q[2] = a[0]*b[1] - a[1]*b[0]; q[3] = l + dot3(a, b);
    float n = sqrtf(q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3]); if (n < 1e-6f) { q[0] = q[1] = 0; q[2] = 1; q[3] = 0; return; }
    for (int i = 0; i < 4; i++) q[i] /= n;
}
void reach(const File& f, Pose& p, bool right, const float* target, float w) {
    int h = f.findBone(right ? "RightHand" : "LeftHand"); if (h < 0 || w <= 0) return;
    int e = f.bone(h).parent, s = f.bone(e).parent, c = f.bone(s).parent; float wq[MAX_BONES][4]; Mat34 m[MAX_BONES];
    for (int b = 0; b <= h; b++) { int u = f.bone(b).parent; Mat34 l = qt(p.q[b], p.t[b]); m[b] = u < 0 ? l : mul(m[u], l); if (u < 0) memcpy(wq[b], p.q[b], 16); else qmul(wq[u], p.q[b], wq[b]); }
    float S[3], E[3], H[3], D[3], P[3]; for (int i = 0; i < 3; i++) { S[i] = m[s].m[i*4+3]; E[i] = m[e].m[i*4+3]; H[i] = m[h].m[i*4+3]; D[i] = H[i] + (target[i] - H[i]) * (w > 1 ? 1 : w) - S[i]; }
    float a = 0, b = 0; for (int i = 0; i < 3; i++) { a += (E[i]-S[i])*(E[i]-S[i]); b += (H[i]-E[i])*(H[i]-E[i]); } a = sqrtf(a); b = sqrtf(b);
    float d = sqrtf(dot3(D, D)); if (d < 1e-5f) return; float full = (a + b) * 0.999f, least = fabsf(a - b) * 1.001f + 1e-4f, dd = d > full ? full : d < least ? least : d;
    for (int i = 0; i < 3; i++) { D[i] /= d; P[i] = E[i] - S[i]; }
    float k = dot3(P, D); for (int i = 0; i < 3; i++) P[i] -= D[i]*k;                       // keep the elbow on its side, pulled down and outwards a little
    P[2] -= 0.02f; P[0] += right ? -0.01f : 0.01f; k = dot3(P, D); for (int i = 0; i < 3; i++) P[i] -= D[i]*k;
    float pl = sqrtf(dot3(P, P)); if (pl < 1e-6f) return;
    float x = (dd*dd + a*a - b*b) / (2*dd), y = a*a - x*x; y = y > 0 ? sqrtf(y) : 0;
    float u0[3], u1[3], v0[3], v1[3], q1[4], q2[4], n1[4], n2[4], iv[4];
    for (int i = 0; i < 3; i++) { u0[i] = E[i] - S[i]; u1[i] = D[i]*x + P[i]/pl*y; v0[i] = H[i] - E[i]; v1[i] = D[i]*dd - u1[i]; }
    turnTo(u0, u1, q1); turnTo(v0, v1, q2); qmul(q1, wq[s], n1); qmul(q2, wq[e], n2);
    for (int i = 0; i < 4; i++) iv[i] = i < 3 ? -wq[c][i] : wq[c][i];
    qmul(iv, n1, p.q[s]); for (int i = 0; i < 4; i++) iv[i] = i < 3 ? -n1[i] : n1[i];
    qmul(iv, n2, p.q[e]);
}
void world(const File& f, const Pose& p, Mat34* o) {
    for (int b = 0; b < p.n; b++) { Mat34 l = qt(p.q[b], p.t[b]); int u = f.bone(b).parent; o[b] = u < 0 ? l : mul(o[u], l); }
}
void palette(const File& f, const Mat34* w, Mat34* o) {
    for (uint32_t b = 0; b < f.h().nBones; b++) { Mat34 i; memcpy(i.m, f.bone(b).invBind, 48); o[b] = mul(w[b], i); }
}
void evaluate(const File& f, int m, float t, bool loop, Mat34* o) { Pose p; Mat34 w[MAX_BONES]; sample(f, m, t, loop, p); world(f, p, w); palette(f, w, o); }
void skin(const File& f, const Model& m, const Mat34* pal, float* pos, float* nrm) {
    const Vertex* v = f.vertices(m);
    for (uint32_t i = 0; i < m.nVertices; i++, v++) {
        float a[12] = {0}; for (int k = 0; k < 4; k++) if (v->weight[k]) for (int j = 0; j < 12; j++) a[j] += pal[v->bone[k]].m[j] * (v->weight[k] / 255.f);
        for (int r = 0; r < 3; r++) {
            const float* w = a + r*4;
            if (pos) pos[i*3+r] = w[0]*v->pos[0] + w[1]*v->pos[1] + w[2]*v->pos[2] + w[3];
            if (nrm) nrm[i*3+r] = (w[0]*v->normal[0] + w[1]*v->normal[1] + w[2]*v->normal[2]) / 127.f;
        }
    }
}

void Player::play(const File& file, int m, bool l, float fs) {
    bool had = f == &file && cur >= 0 && pose.n; f = &file;
    frozen = had && fade < 1; if (frozen) from = pose;
    prev = cur; pt = t; ploop = loop; cur = m; t = 0; loop = l; fadeLen = fs; fade = had && fs > 0 ? 0.f : 1.f;
}
bool Player::finished() const { return cur >= 0 && f && !loop && t >= duration(f->motion(cur), false); }
void Player::update(float dt, void (*adj)(Pose&, void*), void* u) {
    if (!f) return;
    t += dt * speed; pt += dt * speed; sample(*f, cur, t, loop, pose);
    if (loop && cur >= 0) { float d = duration(f->motion(cur), true); if (d > 0 && t > d * 64) t = fmodf(t, d); }
    if (fade < 1) {
        fade += dt / fadeLen;
        if (fade < 1) { if (!frozen) sample(*f, prev, pt, ploop, from); blend(from, pose, fade*fade*(3 - 2*fade), pose); } else fade = 1;
    }
    if (adj) adj(pose, u);
    world(*f, pose, bones); palette(*f, bones, pal);
}

static const char* const NAMES[8] = {"yui", "mio", "ritsu", "tsumugi", "azusa", "sawako", "nodoka", "ui"};
static const uint8_t EYE[8][EYES_N] = {{1,2,6,3,5,1,7,2}, {1,2,6,7,7,3,5,2}, {1,2,6,3,7,1,5,2}, {1,2,6,4,7,3,5,2}, {1,2,6,3,1,7,5,4}, {1,2,6,4,3,7,5,2}, {1,2,6,4,1,7,5,2}, {1,2,6,3,7,1,4,5}};
static const uint8_t MOU[8][MOUTH_N] = {{1,2,3,6,8,5,9}, {1,2,3,6,8,9,9}, {1,2,3,3,7,5,9}, {1,2,3,3,8,5,5}, {1,2,3,6,8,9,9}, {1,2,3,5,8,10,10}, {1,2,3,3,4,9,9}, {1,2,3,3,8,5,5}};
static int girl(const char* s) { for (int i = 0; i < 8; i++) if (!strcmp(s, NAMES[i])) return i; return 0; }
uint8_t eyes(const char* g, Eyes e) { return EYE[girl(g)][e < EYES_N ? e : 0]; }
uint8_t mouth(const char* g, Mouth m) { return MOU[girl(g)][m < MOUTH_N ? m : 0]; }
uint8_t brows(const char*, Brows b) { return (uint8_t)(1 + (b < BROWS_N ? b : 0)); }
bool visible(const Submesh& s, const Face& f) {
    switch (s.group) { case EYES: return s.variant == f.eyes; case MOUTH: return s.variant == f.mouth; case BROWS: return s.variant == f.brows; default: return true; }
}
}
