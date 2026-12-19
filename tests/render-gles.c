/* Linux EGL pbuffer integration test. Only the runtime libraries are needed. */
#define MULIB_IMPL_PARSEC
#define MULIB_IMPL_ARCHML
#define MULIB_IMPL_RENDER_PASS
#define MULIB_IMPL_RENDER_GLES
#include "mulib-render-gles.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
typedef unsigned U;
typedef void *Handle;
extern Handle eglGetDisplay(void *);
extern U eglInitialize(Handle, int *, int *);
extern U eglChooseConfig(Handle, const int *, Handle *, int, int *);
extern Handle eglCreateContext(Handle, Handle, Handle, const int *);
extern Handle eglCreatePbufferSurface(Handle, Handle, const int *);
extern U eglMakeCurrent(Handle, Handle, Handle, Handle);
extern U eglTerminate(Handle);
extern U eglDestroySurface(Handle, Handle);
extern U eglDestroyContext(Handle, Handle);
extern U glCreateShader(U);
extern void glShaderSource(U, int, const char *const *, const int *);
extern void glCompileShader(U);
extern void glGetShaderiv(U, U, int *);
extern void glGetShaderInfoLog(U, int, int *, char *);
extern U glCreateProgram(void);
extern void glAttachShader(U, U);
extern void glLinkProgram(U);
extern void glGetProgramiv(U, U, int *);
extern void glUseProgram(U);
extern int glGetUniformLocation(U, const char *);
extern void glUniform1i(int, int);
extern void glUniform4f(int, float, float, float, float);
extern void glDrawArrays(U, int, int);
extern U glGetError(void);
extern void glGenTextures(int, U *);
extern void glBindTexture(U, U);
extern void glTexParameteri(U, U, int);
extern void glTexImage2D(U, int, int, int, int, int, U, U, const void *);
extern void glDisable(U);
extern void glReadPixels(int, int, int, int, U, U, void *);
extern const unsigned char *glGetString(U);
static U compile(U kind, const char *text) {
  U shader = glCreateShader(kind);
  glShaderSource(shader, 1, &text, NULL);
  glCompileShader(shader);
  int ok = 0;
  glGetShaderiv(shader, 0x8B81, &ok);
  if (!ok) {
    char msg[4096];
    glGetShaderInfoLog(shader, sizeof msg, NULL, msg);
    puts(msg);
    exit(1);
  }
  return shader;
}
int main(void) {
  enum { W = 13, H = 9, RGBA = 0x1908, TEX = 0x0DE1, BYTE = 0x1401 };
  int cfg[] = {0x3033, 1,      0x3040, 64,     0x3024, 8,     0x3023,
               8,      0x3022, 8,      0x3021, 8,      0x3038};
  int size[] = {0x3057, W, 0x3056, H, 0x3038}, version[] = {0x3098, 3, 0x3038},
      count;
  Handle display = eglGetDisplay(NULL), config;
  assert(eglInitialize(display, NULL, NULL));
  assert(eglChooseConfig(display, cfg, &config, 1, &count) && count);
  Handle ctx = eglCreateContext(display, config, NULL, version),
         surface = eglCreatePbufferSurface(display, config, size);
  assert(ctx && surface && eglMakeCurrent(display, surface, surface, ctx));
  printf("Renderer %s\n", glGetString(0x1F01));
  mulib_archml_t *cpu = NULL, *gpu = NULL;
  assert(mulib_archml_load("library/archml/render-cpu.am", NULL, &cpu, NULL) ==
         1);
  assert(mulib_archml_load("library/archml/render-gles.am", NULL, &gpu, NULL) ==
         1);
  const char *v, *f;
  assert(mulib_pass_shaders(gpu, &v, &f));
  U prog = glCreateProgram();
  glAttachShader(prog, compile(0x8B31, v));
  glAttachShader(prog, compile(0x8B30, f));
  glLinkProgram(prog);
  int linked;
  glGetProgramiv(prog, 0x8B82, &linked);
  assert(linked);
  U tex;
  uint8_t input[W * H * 4], out[sizeof input], ref[sizeof input];
  for (size_t i = 0; i < sizeof input; i++)
    input[i] = (uint8_t)(i * 71 + i / 7);
  glGenTextures(1, &tex);
  glBindTexture(TEX, tex);
  glTexParameteri(TEX, 0x2801, 0x2600);
  glTexImage2D(TEX, 0, RGBA, W, H, 0, RGBA, BYTE, input);
  glDisable(0x0BD0);
  mulib_pass_gl gl = {glUseProgram, glGetUniformLocation, glUniform1i,
                      glUniform4f,  glDrawArrays,         glGetError};
  for (int i = 0; i < MULIB_PASS_COUNT; i++) {
    mulib_pass p = {(mulib_pass_op)i,
                    i >= MULIB_PASS_DISK || i == MULIB_PASS_POSTERIZE ? 4.0f
                                                                      : 0.6f,
                    1.3f,
                    6,
                    5,
                    0.2f,
                    0.65f,
                    0.9f,
                    0.8f};
    assert(mulib_pass_run(cpu, &p, W, H, input, sizeof input, ref, sizeof ref));
    assert(mulib_pass_draw(gpu, &p, &gl, prog));
    glReadPixels(0, 0, W, H, RGBA, BYTE, out);
    assert(!glGetError());
    for (size_t j = 0; j < sizeof out; j++)
      if (abs(ref[j] - out[j]) > 1) {
        fprintf(stderr, "op %d byte %zu CPU %d GPU %d\n", i, j, ref[j], out[j]);
        return 1;
      }
  }
  printf("%d passes matched within 1 byte level\n", MULIB_PASS_COUNT);
  mulib_archml_destroy(cpu);
  mulib_archml_destroy(gpu);
  eglMakeCurrent(display, NULL, NULL, NULL);
  eglDestroySurface(display, surface);
  eglDestroyContext(display, ctx);
  eglTerminate(display);
  return 0;
}
