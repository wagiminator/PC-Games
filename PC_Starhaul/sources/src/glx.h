// STARHAUL (native): the few OpenGL functions the game needs, loaded at the start through SDL (OpenGL 3.3 or ES 3.0),
// and helpers for shaders, textures and meshes
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#if defined(_WIN32) && !defined(_WIN64)
#define GLX_API __stdcall
#else
#define GLX_API
#endif
namespace gl {
using GLenum = uint32_t; using GLuint = uint32_t; using GLint = int32_t; using GLsizei = int32_t; using GLboolean = uint8_t;
using String = const uint8_t*; using Void = void;
extern Void (GLX_API *ActiveTexture)(GLenum t);
extern Void (GLX_API *AttachShader)(GLuint p, GLuint s);
extern Void (GLX_API *BindAttribLocation)(GLuint p, GLuint i, const char* n);
extern Void (GLX_API *BindBuffer)(GLenum t, GLuint b);
extern Void (GLX_API *BindFramebuffer)(GLenum t, GLuint f);
extern Void (GLX_API *BindRenderbuffer)(GLenum t, GLuint r);
extern Void (GLX_API *BindTexture)(GLenum t, GLuint x);
extern Void (GLX_API *BindVertexArray)(GLuint a);
extern Void (GLX_API *BlendFuncSeparate)(GLenum a, GLenum b, GLenum c, GLenum d);
extern Void (GLX_API *BlitFramebuffer)(GLint a, GLint b, GLint c, GLint d, GLint e, GLint f, GLint g, GLint h, GLuint mask, GLenum filter);
extern Void (GLX_API *BufferData)(GLenum t, ptrdiff_t n, const void* d, GLenum u);
extern GLenum (GLX_API *CheckFramebufferStatus)(GLenum t);
extern Void (GLX_API *Clear)(GLuint m);
extern Void (GLX_API *ClearColor)(float r, float g, float b, float a);
extern Void (GLX_API *ColorMask)(GLboolean r, GLboolean g, GLboolean b, GLboolean a);
extern Void (GLX_API *CompileShader)(GLuint s);
extern GLuint (GLX_API *CreateProgram)(void);
extern GLuint (GLX_API *CreateShader)(GLenum t);
extern Void (GLX_API *CullFace)(GLenum m);
extern Void (GLX_API *DeleteBuffers)(GLsizei n, const GLuint* b);
extern Void (GLX_API *DeleteFramebuffers)(GLsizei n, const GLuint* b);
extern Void (GLX_API *DeleteProgram)(GLuint p);
extern Void (GLX_API *DeleteRenderbuffers)(GLsizei n, const GLuint* b);
extern Void (GLX_API *DeleteShader)(GLuint s);
extern Void (GLX_API *DeleteTextures)(GLsizei n, const GLuint* b);
extern Void (GLX_API *DeleteVertexArrays)(GLsizei n, const GLuint* b);
extern Void (GLX_API *DepthFunc)(GLenum f);
extern Void (GLX_API *DepthMask)(GLboolean f);
extern Void (GLX_API *Disable)(GLenum c);
extern Void (GLX_API *DrawArrays)(GLenum m, GLint f, GLsizei n);
extern Void (GLX_API *DrawElements)(GLenum m, GLsizei n, GLenum t, const void* o);
extern Void (GLX_API *Enable)(GLenum c);
extern Void (GLX_API *EnableVertexAttribArray)(GLuint i);
extern Void (GLX_API *Finish)(void);
extern Void (GLX_API *FramebufferRenderbuffer)(GLenum t, GLenum a, GLenum rt, GLuint r);
extern Void (GLX_API *FramebufferTexture2D)(GLenum t, GLenum a, GLenum tt, GLuint x, GLint l);
extern Void (GLX_API *GenBuffers)(GLsizei n, GLuint* b);
extern Void (GLX_API *GenFramebuffers)(GLsizei n, GLuint* b);
extern Void (GLX_API *GenRenderbuffers)(GLsizei n, GLuint* b);
extern Void (GLX_API *GenTextures)(GLsizei n, GLuint* b);
extern Void (GLX_API *GenVertexArrays)(GLsizei n, GLuint* b);
extern Void (GLX_API *GenerateMipmap)(GLenum t);
extern GLenum (GLX_API *GetError)(void);
extern Void (GLX_API *GetIntegerv)(GLenum n, GLint* v);
extern Void (GLX_API *GetProgramInfoLog)(GLuint p, GLsizei m, GLsizei* l, char* s);
extern Void (GLX_API *GetProgramiv)(GLuint p, GLenum n, GLint* v);
extern Void (GLX_API *GetShaderInfoLog)(GLuint p, GLsizei m, GLsizei* l, char* s);
extern Void (GLX_API *GetShaderiv)(GLuint p, GLenum n, GLint* v);
extern String (GLX_API *GetString)(GLenum n);
extern GLint (GLX_API *GetUniformLocation)(GLuint p, const char* n);
extern Void (GLX_API *LinkProgram)(GLuint p);
extern Void (GLX_API *PixelStorei)(GLenum n, GLint v);
extern Void (GLX_API *ReadPixels)(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, void* d);
extern Void (GLX_API *RenderbufferStorage)(GLenum t, GLenum f, GLsizei w, GLsizei h);
extern Void (GLX_API *RenderbufferStorageMultisample)(GLenum t, GLsizei s, GLenum f, GLsizei w, GLsizei h);
extern Void (GLX_API *ShaderSource)(GLuint s, GLsizei n, const char* const* src, const GLint* l);
extern Void (GLX_API *TexImage2D)(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum ty, const void* d);
extern Void (GLX_API *TexParameteri)(GLenum t, GLenum n, GLint v);
extern Void (GLX_API *TexSubImage2D)(GLenum t, GLint l, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum ty, const void* d);
extern Void (GLX_API *Uniform1f)(GLint l, float a);
extern Void (GLX_API *Uniform1i)(GLint l, GLint a);
extern Void (GLX_API *Uniform2f)(GLint l, float a, float b);
extern Void (GLX_API *Uniform3f)(GLint l, float a, float b, float c);
extern Void (GLX_API *Uniform4f)(GLint l, float a, float b, float c, float d);
extern Void (GLX_API *Uniform3fv)(GLint l, GLsizei n, const float* v);
extern Void (GLX_API *Uniform1fv)(GLint l, GLsizei n, const float* v);
extern Void (GLX_API *UniformMatrix3fv)(GLint l, GLsizei n, GLboolean t, const float* v);
extern Void (GLX_API *UniformMatrix4fv)(GLint l, GLsizei n, GLboolean t, const float* v);
extern Void (GLX_API *UseProgram)(GLuint p);
extern Void (GLX_API *VertexAttribPointer)(GLuint i, GLint n, GLenum t, GLboolean norm, GLsizei s, const void* o);
extern Void (GLX_API *Viewport)(GLint x, GLint y, GLsizei w, GLsizei h);

enum : GLenum {
  FALSE_ = 0, TRUE_ = 1, POINTS = 0, LINES = 1, TRIANGLES = 4, ONE = 1, ZERO = 0, SRC_ALPHA = 0x302, ONE_MINUS_SRC_ALPHA = 0x303, LEQUAL = 0x203, BACK = 0x405, FRONT = 0x404,
  CULL_FACE = 0xB44, DEPTH_TEST = 0xB71, BLEND = 0xBE2, MULTISAMPLE = 0x809D, PROGRAM_POINT_SIZE = 0x8642, UNPACK_ALIGNMENT = 0xCF5, UNPACK_ROW_LENGTH = 0xCF2, PACK_ALIGNMENT = 0xD05,
  TEXTURE_2D = 0xDE1, TEXTURE0 = 0x84C0, UNSIGNED_BYTE = 0x1401, UNSIGNED_INT = 0x1405, FLOAT = 0x1406, HALF_FLOAT = 0x140B, RGB = 0x1907, RGBA = 0x1908, RGBA8 = 0x8058, SRGB8_ALPHA8 = 0x8C43,
  RGBA16F = 0x881A, R11F_G11F_B10F = 0x8C3A, UNSIGNED_INT_10F_11F_11F_REV = 0x8C3B, DEPTH_COMPONENT24 = 0x81A6, NEAREST = 0x2600, LINEAR = 0x2601, LINEAR_MIPMAP_LINEAR = 0x2703,
  TEXTURE_MAG_FILTER = 0x2800, TEXTURE_MIN_FILTER = 0x2801, TEXTURE_WRAP_S = 0x2802, TEXTURE_WRAP_T = 0x2803, REPEAT = 0x2901, CLAMP_TO_EDGE = 0x812F, MIRRORED_REPEAT = 0x8370, TEXTURE_MAX_ANISOTROPY = 0x84FE,
  ARRAY_BUFFER = 0x8892, ELEMENT_ARRAY_BUFFER = 0x8893, STATIC_DRAW = 0x88E4, FRAGMENT_SHADER = 0x8B30, VERTEX_SHADER = 0x8B31, COMPILE_STATUS = 0x8B81, LINK_STATUS = 0x8B82,
  FRAMEBUFFER = 0x8D40, READ_FRAMEBUFFER = 0x8CA8, DRAW_FRAMEBUFFER = 0x8CA9, RENDERBUFFER = 0x8D41, COLOR_ATTACHMENT0 = 0x8CE0, DEPTH_ATTACHMENT = 0x8D00, FRAMEBUFFER_COMPLETE = 0x8CD5,
  COLOR_BUFFER_BIT = 0x4000, DEPTH_BUFFER_BIT = 0x100, VENDOR = 0x1F00, RENDERER = 0x1F01, VERSION = 0x1F02, MAX_SAMPLES = 0x8D57, MAX_TEXTURE_SIZE = 0xD33,
};
extern bool es;         // OpenGL ES instead of desktop OpenGL
extern bool anisotropy;
bool load();

/* ---------- helpers ---------- */
struct Program {
  GLuint id = 0;
  std::unordered_map<std::string, GLint> loc;
  GLint at(const char* n);
  void use() const { UseProgram(id); }
  void f(const char* n, double a) { Uniform1f(at(n), (float)a); }
  void i(const char* n, int a) { Uniform1i(at(n), a); }
  void v2(const char* n, double a, double b) { Uniform2f(at(n), (float)a, (float)b); }
  void v3(const char* n, double a, double b, double c) { Uniform3f(at(n), (float)a, (float)b, (float)c); }
  void v4(const char* n, double a, double b, double c, double d) { Uniform4f(at(n), (float)a, (float)b, (float)c, (float)d); }
  void m3(const char* n, const float* m) { UniformMatrix3fv(at(n), 1, FALSE_, m); }
  void m4(const char* n, const float* m) { UniformMatrix4fv(at(n), 1, FALSE_, m); }
};
// attributes: 0 position, 1 normal, 2 uv, 3 colour, 4 light, 5 card
bool compile(Program& p, const std::string& name, const std::string& defines, const char* vert, const char* frag);

struct TexOpt { bool srgb = true, mipmaps = true, flip = true; GLenum wrapS = REPEAT, wrapT = CLAMP_TO_EDGE; int aniso = 2; };
// RGBA pixels with straight alpha
GLuint texture(const uint8_t* rgba, int w, int h, const TexOpt& o);

struct Mesh { GLuint vao = 0, vbo[6] = {}, ibo = 0; int count = 0; bool indexed = false; GLenum mode = TRIANGLES; void draw() const; };
void attrib(Mesh& m, int index, const std::vector<float>& data, int size);
void indices(Mesh& m, const std::vector<uint32_t>& idx);

// a picture to draw into: a texture, optionally with depth and multisampling
struct Target {
  GLuint fbo = 0, tex = 0, depth = 0, msFbo = 0, msColor = 0, msDepth = 0;
  int w = 0, h = 0, samples = 0;
  bool make(int w, int h, GLenum format, bool depthBuffer, int samples);
  void drop();
  void bind() const { BindFramebuffer(FRAMEBUFFER, msFbo ? msFbo : fbo); Viewport(0, 0, w, h); }
  void resolve() const;
};
}  // namespace gl
