// Loader and pose evaluator for chibi.bin / props.bin (layout: FORMAT.md). C++17, no dependencies, no GL, no exceptions/RTTI.
// Space: metres-like units, Z up, characters face -Y. Matrices are 3 rows x 4 (row-major): upload as vec4[3] per bone and do
//   vec4 p=vec4(pos,1.); world=vec3(dot(B[3*i],p),dot(B[3*i+1],p),dot(B[3*i+2],p));
#pragma once
#include <cstdint>
#include <cstddef>
namespace chibi {
enum { MAX_BONES = 32 };
struct Mat34 { float m[12]; };                       // rows; m[3],m[7],m[11] = translation
Mat34 identity();
Mat34 mul(const Mat34& a, const Mat34& b);           // a*b: b is applied first
Mat34 inverseRigid(const Mat34& a);                  // rotation+translation only
Mat34 trs(float x, float y, float z, float yawDeg = 0, float scale = 1);  // place something standing on the floor
void point(const Mat34& m, const float p[3], float out[3]);

struct Vertex { float pos[3]; int8_t normal[4]; float uv[2]; uint8_t color[4], bone[4], weight[4]; };   // 36 bytes, weights sum to 255
struct Texture { char file[40]; uint16_t w, h; uint32_t alpha; };                                      // 48 bytes; alpha=1: has transparent texels
struct Bone { char name[24]; int32_t parent; float t[3], q[4], invBind[12]; };                         // 104 bytes, parents come first
enum MotionFlags { LOOP = 1, SEATED = 2, ROOTMOVE = 4, CLOSED = 8, FLOOR = 16 };  // SEATED: on a chair, FLOOR: kneeling/lying, CLOSED: last frame repeats the first
struct Motion { char name[16]; uint32_t frames; float fps; uint32_t flags; float tscale, rootStart[2], rootDelta[2], hipMin; uint32_t data, pad[2]; };  // 64 bytes
enum SubmeshFlags { BLEND = 1, TWOSIDED = 2, ALPHATEST = 4 };
enum Group { ALWAYS = 0, EYES = 1, MOUTH = 2, BROWS = 3 };
struct Submesh { char name[16]; uint32_t first, count; int32_t texture; uint32_t flags; uint8_t group, variant; uint16_t pad; uint32_t pad2; };  // 40 bytes, uint16 indices, CCW front
struct Model { char name[32]; uint32_t vertices, nVertices, indices, nIndices, submeshes, nSubmeshes; float lo[3], hi[3]; int32_t attach, pad; };  // 88 bytes
struct Header { char magic[4]; uint32_t version, size, nTextures, textures, nBones, bones, nMotions, motions, nModels, models, vertexSize, pad[4]; };

// looks that exist for every girl under her own variant number (a girl who lacks one gets her nearest)
enum Eyes { EYES_OPEN, EYES_CLOSED, EYES_HAPPY, EYES_SURPRISED, EYES_SPARKLE, EYES_HALF, EYES_FLAT, EYES_SQUEEZED, EYES_N };   // HALF: deadpan lids, FLAT: comic lines, SQUEEZED: >_<
enum Mouth { MOUTH_CLOSED, MOUTH_HALF, MOUTH_OPEN, MOUTH_BIG, MOUTH_SMALL, MOUTH_SAD, MOUTH_POUT, MOUTH_N };
enum Brows { BROWS_NORMAL, BROWS_WORRIED, BROWS_ANGRY, BROWS_N };
struct Face { uint8_t eyes = 1, mouth = 1, brows = 1; };                  // raw variant numbers (1-based), 0 = hide

struct File {
    const uint8_t* d = nullptr; size_t size = 0; bool owned = false;
    ~File(); File() = default; File(const File&) = delete; File& operator=(const File&) = delete;
    bool load(const char* path);                     // reads the whole file (chibi.bin about 1.3 MB)
    bool attach(const void* mem, size_t n);          // use memory you keep alive; must be 4-byte aligned
    void clear();
    const Header& h() const { return *(const Header*)d; }
    const Texture& texture(int i) const { return ((const Texture*)(d + h().textures))[i]; }
    const Bone& bone(int i) const { return ((const Bone*)(d + h().bones))[i]; }
    const Motion& motion(int i) const { return ((const Motion*)(d + h().motions))[i]; }
    const Model& model(int i) const { return ((const Model*)(d + h().models))[i]; }
    const Vertex* vertices(const Model& m) const { return (const Vertex*)(d + m.vertices); }
    const uint16_t* indices(const Model& m) const { return (const uint16_t*)(d + m.indices); }
    const Submesh* submeshes(const Model& m) const { return (const Submesh*)(d + m.submeshes); }
    int findBone(const char* name) const;            // -1 if absent
    int findMotion(const char* name) const;          // "0010"; findMotion(10) does the same
    int findMotion(int number) const;
    int findModel(const char* name) const;
};

struct Pose { int n = 0; float q[MAX_BONES][4], t[MAX_BONES][3]; };       // local transforms
float duration(const Motion& m, bool loop);          // seconds of one pass / one loop period
void sample(const File& f, int motion, float time, bool loop, Pose& out);
void blend(const Pose& a, const Pose& b, float w, Pose& out);             // w=0: a, 1: b; out may be a or b
void rotateLocal(Pose& p, int bone, float x, float y, float z);           // extra turn in the bone's own axes, degrees (look around with the head)
void reach(const File& f, Pose& p, bool right, const float target[3], float w = 1);   // bends one arm so that the hand joint goes to a model-space point (w: 0..1 mix), e.g. to lift a cup
void world(const File& f, const Pose& p, Mat34* bones);                   // model-space matrix of every bone
void palette(const File& f, const Mat34* bones, Mat34* out);              // bones * inverse bind, for the shader
void evaluate(const File& f, int motion, float time, bool loop, Mat34* out);   // sample+world+palette
void skin(const File& f, const Model& m, const Mat34* pal, float* pos3, float* normal3);   // CPU skinning; either output may be null

// plays motions with a crossfade
struct Player {
    const File* f = nullptr; int cur = -1, prev = -1; float t = 0, pt = 0, fade = 1, fadeLen = 0, speed = 1; bool loop = true, ploop = true;
    Pose from, pose; bool frozen = false; Mat34 bones[MAX_BONES], pal[MAX_BONES];
    void play(const File& file, int motion, bool looped, float fadeSec = 0.2f);   // restart allowed; interrupting a fade continues from the shown pose
    bool finished() const;                                                        // a non-looped motion reached its end
    void update(float dt, void (*adjust)(Pose&, void*) = nullptr, void* user = nullptr);   // fills pose, bones, pal
};

uint8_t eyes(const char* girl, Eyes e);              // the girl's variant numbers for a look
uint8_t mouth(const char* girl, Mouth m);
uint8_t brows(const char* girl, Brows b);
bool visible(const Submesh& s, const Face& f);       // draw this submesh?
}
