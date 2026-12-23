#include "glx.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdio>

namespace gl {
Void (GLX_API *ActiveTexture)(GLenum t) = nullptr;
Void (GLX_API *AttachShader)(GLuint p, GLuint s) = nullptr;
Void (GLX_API *BindAttribLocation)(GLuint p, GLuint i, const char* n) = nullptr;
Void (GLX_API *BindBuffer)(GLenum t, GLuint b) = nullptr;
Void (GLX_API *BindFramebuffer)(GLenum t, GLuint f) = nullptr;
Void (GLX_API *BindRenderbuffer)(GLenum t, GLuint r) = nullptr;
Void (GLX_API *BindTexture)(GLenum t, GLuint x) = nullptr;
Void (GLX_API *BindVertexArray)(GLuint a) = nullptr;
Void (GLX_API *BlendFuncSeparate)(GLenum a, GLenum b, GLenum c, GLenum d) = nullptr;
Void (GLX_API *BlitFramebuffer)(GLint a, GLint b, GLint c, GLint d, GLint e, GLint f, GLint g, GLint h, GLuint mask, GLenum filter) = nullptr;
Void (GLX_API *BufferData)(GLenum t, ptrdiff_t n, const void* d, GLenum u) = nullptr;
GLenum (GLX_API *CheckFramebufferStatus)(GLenum t) = nullptr;
Void (GLX_API *Clear)(GLuint m) = nullptr;
Void (GLX_API *ClearColor)(float r, float g, float b, float a) = nullptr;
Void (GLX_API *ColorMask)(GLboolean r, GLboolean g, GLboolean b, GLboolean a) = nullptr;
Void (GLX_API *CompileShader)(GLuint s) = nullptr;
GLuint (GLX_API *CreateProgram)(void) = nullptr;
GLuint (GLX_API *CreateShader)(GLenum t) = nullptr;
Void (GLX_API *CullFace)(GLenum m) = nullptr;
Void (GLX_API *DeleteBuffers)(GLsizei n, const GLuint* b) = nullptr;
Void (GLX_API *DeleteFramebuffers)(GLsizei n, const GLuint* b) = nullptr;
Void (GLX_API *DeleteProgram)(GLuint p) = nullptr;
Void (GLX_API *DeleteRenderbuffers)(GLsizei n, const GLuint* b) = nullptr;
Void (GLX_API *DeleteShader)(GLuint s) = nullptr;
Void (GLX_API *DeleteTextures)(GLsizei n, const GLuint* b) = nullptr;
Void (GLX_API *DeleteVertexArrays)(GLsizei n, const GLuint* b) = nullptr;
Void (GLX_API *DepthFunc)(GLenum f) = nullptr;
Void (GLX_API *DepthMask)(GLboolean f) = nullptr;
Void (GLX_API *Disable)(GLenum c) = nullptr;
Void (GLX_API *DrawArrays)(GLenum m, GLint f, GLsizei n) = nullptr;
Void (GLX_API *DrawElements)(GLenum m, GLsizei n, GLenum t, const void* o) = nullptr;
Void (GLX_API *Enable)(GLenum c) = nullptr;
Void (GLX_API *EnableVertexAttribArray)(GLuint i) = nullptr;
Void (GLX_API *Finish)(void) = nullptr;
Void (GLX_API *FramebufferRenderbuffer)(GLenum t, GLenum a, GLenum rt, GLuint r) = nullptr;
Void (GLX_API *FramebufferTexture2D)(GLenum t, GLenum a, GLenum tt, GLuint x, GLint l) = nullptr;
Void (GLX_API *GenBuffers)(GLsizei n, GLuint* b) = nullptr;
Void (GLX_API *GenFramebuffers)(GLsizei n, GLuint* b) = nullptr;
Void (GLX_API *GenRenderbuffers)(GLsizei n, GLuint* b) = nullptr;
Void (GLX_API *GenTextures)(GLsizei n, GLuint* b) = nullptr;
Void (GLX_API *GenVertexArrays)(GLsizei n, GLuint* b) = nullptr;
Void (GLX_API *GenerateMipmap)(GLenum t) = nullptr;
GLenum (GLX_API *GetError)(void) = nullptr;
Void (GLX_API *GetIntegerv)(GLenum n, GLint* v) = nullptr;
Void (GLX_API *GetProgramInfoLog)(GLuint p, GLsizei m, GLsizei* l, char* s) = nullptr;
Void (GLX_API *GetProgramiv)(GLuint p, GLenum n, GLint* v) = nullptr;
Void (GLX_API *GetShaderInfoLog)(GLuint p, GLsizei m, GLsizei* l, char* s) = nullptr;
Void (GLX_API *GetShaderiv)(GLuint p, GLenum n, GLint* v) = nullptr;
String (GLX_API *GetString)(GLenum n) = nullptr;
GLint (GLX_API *GetUniformLocation)(GLuint p, const char* n) = nullptr;
Void (GLX_API *LinkProgram)(GLuint p) = nullptr;
Void (GLX_API *PixelStorei)(GLenum n, GLint v) = nullptr;
Void (GLX_API *ReadPixels)(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, void* d) = nullptr;
Void (GLX_API *RenderbufferStorage)(GLenum t, GLenum f, GLsizei w, GLsizei h) = nullptr;
Void (GLX_API *RenderbufferStorageMultisample)(GLenum t, GLsizei s, GLenum f, GLsizei w, GLsizei h) = nullptr;
Void (GLX_API *ShaderSource)(GLuint s, GLsizei n, const char* const* src, const GLint* l) = nullptr;
Void (GLX_API *TexImage2D)(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum ty, const void* d) = nullptr;
Void (GLX_API *TexParameteri)(GLenum t, GLenum n, GLint v) = nullptr;
Void (GLX_API *TexSubImage2D)(GLenum t, GLint l, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum ty, const void* d) = nullptr;
Void (GLX_API *Uniform1f)(GLint l, float a) = nullptr;
Void (GLX_API *Uniform1i)(GLint l, GLint a) = nullptr;
Void (GLX_API *Uniform2f)(GLint l, float a, float b) = nullptr;
Void (GLX_API *Uniform3f)(GLint l, float a, float b, float c) = nullptr;
Void (GLX_API *Uniform4f)(GLint l, float a, float b, float c, float d) = nullptr;
Void (GLX_API *Uniform3fv)(GLint l, GLsizei n, const float* v) = nullptr;
Void (GLX_API *Uniform1fv)(GLint l, GLsizei n, const float* v) = nullptr;
Void (GLX_API *UniformMatrix3fv)(GLint l, GLsizei n, GLboolean t, const float* v) = nullptr;
Void (GLX_API *UniformMatrix4fv)(GLint l, GLsizei n, GLboolean t, const float* v) = nullptr;
Void (GLX_API *UseProgram)(GLuint p) = nullptr;
Void (GLX_API *VertexAttribPointer)(GLuint i, GLint n, GLenum t, GLboolean norm, GLsizei s, const void* o) = nullptr;
Void (GLX_API *Viewport)(GLint x, GLint y, GLsizei w, GLsizei h) = nullptr;
bool es = false, anisotropy = false;

template <class T> static bool get(T& f, const char* name) {
  f = (T)SDL_GL_GetProcAddress(name);
  if (!f) std::fprintf(stderr, "OpenGL: %s missing\n", name);
  return f != nullptr;
}
bool load() {
  bool ok = true;
  ok &= get(ActiveTexture, "glActiveTexture");
  ok &= get(AttachShader, "glAttachShader");
  ok &= get(BindAttribLocation, "glBindAttribLocation");
  ok &= get(BindBuffer, "glBindBuffer");
  ok &= get(BindFramebuffer, "glBindFramebuffer");
  ok &= get(BindRenderbuffer, "glBindRenderbuffer");
  ok &= get(BindTexture, "glBindTexture");
  ok &= get(BindVertexArray, "glBindVertexArray");
  ok &= get(BlendFuncSeparate, "glBlendFuncSeparate");
  ok &= get(BlitFramebuffer, "glBlitFramebuffer");
  ok &= get(BufferData, "glBufferData");
  ok &= get(CheckFramebufferStatus, "glCheckFramebufferStatus");
  ok &= get(Clear, "glClear");
  ok &= get(ClearColor, "glClearColor");
  ok &= get(ColorMask, "glColorMask");
  ok &= get(CompileShader, "glCompileShader");
  ok &= get(CreateProgram, "glCreateProgram");
  ok &= get(CreateShader, "glCreateShader");
  ok &= get(CullFace, "glCullFace");
  ok &= get(DeleteBuffers, "glDeleteBuffers");
  ok &= get(DeleteFramebuffers, "glDeleteFramebuffers");
  ok &= get(DeleteProgram, "glDeleteProgram");
  ok &= get(DeleteRenderbuffers, "glDeleteRenderbuffers");
  ok &= get(DeleteShader, "glDeleteShader");
  ok &= get(DeleteTextures, "glDeleteTextures");
  ok &= get(DeleteVertexArrays, "glDeleteVertexArrays");
  ok &= get(DepthFunc, "glDepthFunc");
  ok &= get(DepthMask, "glDepthMask");
  ok &= get(Disable, "glDisable");
  ok &= get(DrawArrays, "glDrawArrays");
  ok &= get(DrawElements, "glDrawElements");
  ok &= get(Enable, "glEnable");
  ok &= get(EnableVertexAttribArray, "glEnableVertexAttribArray");
  ok &= get(Finish, "glFinish");
  ok &= get(FramebufferRenderbuffer, "glFramebufferRenderbuffer");
  ok &= get(FramebufferTexture2D, "glFramebufferTexture2D");
  ok &= get(GenBuffers, "glGenBuffers");
  ok &= get(GenFramebuffers, "glGenFramebuffers");
  ok &= get(GenRenderbuffers, "glGenRenderbuffers");
  ok &= get(GenTextures, "glGenTextures");
  ok &= get(GenVertexArrays, "glGenVertexArrays");
  ok &= get(GenerateMipmap, "glGenerateMipmap");
  ok &= get(GetError, "glGetError");
  ok &= get(GetIntegerv, "glGetIntegerv");
  ok &= get(GetProgramInfoLog, "glGetProgramInfoLog");
  ok &= get(GetProgramiv, "glGetProgramiv");
  ok &= get(GetShaderInfoLog, "glGetShaderInfoLog");
  ok &= get(GetShaderiv, "glGetShaderiv");
  ok &= get(GetString, "glGetString");
  ok &= get(GetUniformLocation, "glGetUniformLocation");
  ok &= get(LinkProgram, "glLinkProgram");
  ok &= get(PixelStorei, "glPixelStorei");
  ok &= get(ReadPixels, "glReadPixels");
  ok &= get(RenderbufferStorage, "glRenderbufferStorage");
  ok &= get(RenderbufferStorageMultisample, "glRenderbufferStorageMultisample");
  ok &= get(ShaderSource, "glShaderSource");
  ok &= get(TexImage2D, "glTexImage2D");
  ok &= get(TexParameteri, "glTexParameteri");
  ok &= get(TexSubImage2D, "glTexSubImage2D");
  ok &= get(Uniform1f, "glUniform1f");
  ok &= get(Uniform1i, "glUniform1i");
  ok &= get(Uniform2f, "glUniform2f");
  ok &= get(Uniform3f, "glUniform3f");
  ok &= get(Uniform4f, "glUniform4f");
  ok &= get(Uniform3fv, "glUniform3fv");
  ok &= get(Uniform1fv, "glUniform1fv");
  ok &= get(UniformMatrix3fv, "glUniformMatrix3fv");
  ok &= get(UniformMatrix4fv, "glUniformMatrix4fv");
  ok &= get(UseProgram, "glUseProgram");
  ok &= get(VertexAttribPointer, "glVertexAttribPointer");
  ok &= get(Viewport, "glViewport");
  int prof = 0;
  SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &prof);
  es = prof == SDL_GL_CONTEXT_PROFILE_ES;
  anisotropy = SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic") || SDL_GL_ExtensionSupported("GL_ARB_texture_filter_anisotropic");
  return ok;
}

GLint Program::at(const char* n) {
  auto it = loc.find(n);
  if (it != loc.end()) return it->second;
  return loc[n] = GetUniformLocation(id, n);
}
bool compile(Program& p, const std::string& name, const std::string& defines, const char* vert, const char* frag) {
  std::string head = es ? "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;\n" : "#version 330 core\n";
  head += defines;
  GLuint s[2];
  const char* src[2] = {vert, frag};
  bool ok = true;
  p.id = CreateProgram();
  for (int i = 0; i < 2; i++) {
    s[i] = CreateShader(i ? FRAGMENT_SHADER : VERTEX_SHADER);
    const char* parts[2] = {head.c_str(), src[i]};
    ShaderSource(s[i], 2, parts, nullptr);
    CompileShader(s[i]);
    GLint st = 0;
    GetShaderiv(s[i], COMPILE_STATUS, &st);
    if (!st) { char log[2000] = ""; GetShaderInfoLog(s[i], sizeof log, nullptr, log); std::fprintf(stderr, "shader %s (%s):\n%s\n", name.c_str(), i ? "fragment" : "vertex", log); ok = false; }
    AttachShader(p.id, s[i]);
  }
  static const char* names[6] = {"position", "normal", "uv", "color", "light", "card"};
  for (GLuint i = 0; i < 6; i++) BindAttribLocation(p.id, i, names[i]);
  LinkProgram(p.id);
  GLint st = 0;
  GetProgramiv(p.id, LINK_STATUS, &st);
  if (!st) { char log[2000] = ""; GetProgramInfoLog(p.id, sizeof log, nullptr, log); std::fprintf(stderr, "shader %s (link):\n%s\n", name.c_str(), log); ok = false; }
  for (GLuint x : s) DeleteShader(x);
  return ok;
}

GLuint texture(const uint8_t* px, int w, int h, const TexOpt& o) {
  GLuint t = 0;
  GenTextures(1, &t);
  BindTexture(TEXTURE_2D, t);
  PixelStorei(UNPACK_ALIGNMENT, 4);
  std::vector<uint8_t> up;
  if (o.flip && px) {  // the first row of the picture is the top one, the first row of a texture the bottom one
    up.resize((size_t)w * h * 4);
    for (int y = 0; y < h; y++) std::copy(px + (size_t)y * w * 4, px + (size_t)(y + 1) * w * 4, up.begin() + (size_t)(h - 1 - y) * w * 4);
    px = up.data();
  }
  TexImage2D(TEXTURE_2D, 0, o.srgb ? SRGB8_ALPHA8 : RGBA8, w, h, 0, RGBA, UNSIGNED_BYTE, px);
  TexParameteri(TEXTURE_2D, TEXTURE_WRAP_S, o.wrapS);
  TexParameteri(TEXTURE_2D, TEXTURE_WRAP_T, o.wrapT);
  TexParameteri(TEXTURE_2D, TEXTURE_MAG_FILTER, LINEAR);
  TexParameteri(TEXTURE_2D, TEXTURE_MIN_FILTER, o.mipmaps ? LINEAR_MIPMAP_LINEAR : LINEAR);
  if (anisotropy && o.aniso > 1) TexParameteri(TEXTURE_2D, TEXTURE_MAX_ANISOTROPY, o.aniso);
  if (o.mipmaps) GenerateMipmap(TEXTURE_2D);
  return t;
}

void Mesh::draw() const {
  BindVertexArray(vao);
  if (indexed) DrawElements(mode, count, UNSIGNED_INT, nullptr); else DrawArrays(mode, 0, count);
}
void attrib(Mesh& m, int index, const std::vector<float>& d, int size) {
  if (!m.vao) GenVertexArrays(1, &m.vao);
  BindVertexArray(m.vao);
  GenBuffers(1, &m.vbo[index]);
  BindBuffer(ARRAY_BUFFER, m.vbo[index]);
  BufferData(ARRAY_BUFFER, (ptrdiff_t)(d.size() * 4), d.data(), STATIC_DRAW);
  EnableVertexAttribArray((GLuint)index);
  VertexAttribPointer((GLuint)index, size, FLOAT, FALSE_, 0, nullptr);
  if (index == 0 && !m.indexed) m.count = (int)(d.size() / size);
}
void indices(Mesh& m, const std::vector<uint32_t>& idx) {
  if (!m.vao) GenVertexArrays(1, &m.vao);
  BindVertexArray(m.vao);
  GenBuffers(1, &m.ibo);
  BindBuffer(ELEMENT_ARRAY_BUFFER, m.ibo);
  BufferData(ELEMENT_ARRAY_BUFFER, (ptrdiff_t)(idx.size() * 4), idx.data(), STATIC_DRAW);
  m.indexed = true; m.count = (int)idx.size();
}

void Target::drop() {
  if (tex) DeleteTextures(1, &tex);
  for (GLuint* r : {&depth, &msColor, &msDepth}) if (*r) DeleteRenderbuffers(1, r);
  for (GLuint* f : {&fbo, &msFbo}) if (*f) DeleteFramebuffers(1, f);
  *this = Target();
}
bool Target::make(int W, int H, GLenum format, bool depthBuffer, int smp) {
  drop();
  w = W; h = H;
  GLint most = 0;
  GetIntegerv(MAX_SAMPLES, &most);
  samples = std::min(smp, (int)most);
  GenTextures(1, &tex);
  BindTexture(TEXTURE_2D, tex);
  if (format == R11F_G11F_B10F) TexImage2D(TEXTURE_2D, 0, format, w, h, 0, RGB, UNSIGNED_INT_10F_11F_11F_REV, nullptr);
  else TexImage2D(TEXTURE_2D, 0, format, w, h, 0, RGBA, format == RGBA16F ? HALF_FLOAT : UNSIGNED_BYTE, nullptr);
  for (GLenum p : {TEXTURE_WRAP_S, TEXTURE_WRAP_T}) TexParameteri(TEXTURE_2D, p, CLAMP_TO_EDGE);
  for (GLenum p : {TEXTURE_MIN_FILTER, TEXTURE_MAG_FILTER}) TexParameteri(TEXTURE_2D, p, LINEAR);
  GenFramebuffers(1, &fbo);
  BindFramebuffer(FRAMEBUFFER, fbo);
  FramebufferTexture2D(FRAMEBUFFER, COLOR_ATTACHMENT0, TEXTURE_2D, tex, 0);
  if (depthBuffer && samples <= 1) {
    GenRenderbuffers(1, &depth);
    BindRenderbuffer(RENDERBUFFER, depth);
    RenderbufferStorage(RENDERBUFFER, DEPTH_COMPONENT24, w, h);
    FramebufferRenderbuffer(FRAMEBUFFER, DEPTH_ATTACHMENT, RENDERBUFFER, depth);
  }
  bool ok = CheckFramebufferStatus(FRAMEBUFFER) == FRAMEBUFFER_COMPLETE;
  if (ok && samples > 1) {
    GenFramebuffers(1, &msFbo);
    BindFramebuffer(FRAMEBUFFER, msFbo);
    GenRenderbuffers(1, &msColor);
    BindRenderbuffer(RENDERBUFFER, msColor);
    RenderbufferStorageMultisample(RENDERBUFFER, samples, format, w, h);
    FramebufferRenderbuffer(FRAMEBUFFER, COLOR_ATTACHMENT0, RENDERBUFFER, msColor);
    if (depthBuffer) {
      GenRenderbuffers(1, &msDepth);
      BindRenderbuffer(RENDERBUFFER, msDepth);
      RenderbufferStorageMultisample(RENDERBUFFER, samples, DEPTH_COMPONENT24, w, h);
      FramebufferRenderbuffer(FRAMEBUFFER, DEPTH_ATTACHMENT, RENDERBUFFER, msDepth);
    }
    ok = CheckFramebufferStatus(FRAMEBUFFER) == FRAMEBUFFER_COMPLETE;
  }
  while (GetError()) {}
  BindFramebuffer(FRAMEBUFFER, 0);
  return ok;
}
void Target::resolve() const {
  if (!msFbo) return;
  BindFramebuffer(READ_FRAMEBUFFER, msFbo);
  BindFramebuffer(DRAW_FRAMEBUFFER, fbo);
  BlitFramebuffer(0, 0, w, h, 0, 0, w, h, COLOR_BUFFER_BIT, NEAREST);
  BindFramebuffer(FRAMEBUFFER, fbo);
}
}  // namespace gl
