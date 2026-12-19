/** @file mulib-render-gles.h
 * @brief Submit render-pass operations to a current OpenGL ES 3 context.
 */
#ifndef MULIB_RENDER_GLES_H
#define MULIB_RENDER_GLES_H
#include "mulib-render-pass.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/** Borrowed GLES entry points with the platform C calling convention. */
typedef struct {
  void (*UseProgram)(unsigned);
  int (*GetUniformLocation)(unsigned, const char *);
  void (*Uniform1i)(int, int);
  void (*Uniform4f)(int, float, float, float, float);
  void (*DrawArrays)(unsigned, int, int);
  unsigned (*GetError)(void);
} mulib_pass_gl;
/** Submit one full-screen draw against caller-bound targets and a linked
 * program. */
bool mulib_pass_draw(const mulib_archml_t *profile, const mulib_pass *p,
                     const mulib_pass_gl *gl, unsigned program);

#ifdef MULIB_IMPL_RENDER_GLES

bool mulib_pass_draw(const mulib_archml_t *profile, const mulib_pass *p,
                     const mulib_pass_gl *gl, unsigned program) {
  if (!mulib_pass_valid(p) || mulib_pass_device(profile) != MULIB_PASS_GLES ||
      !gl || !program || !gl->UseProgram || !gl->GetUniformLocation ||
      !gl->Uniform1i || !gl->Uniform4f || !gl->DrawArrays || !gl->GetError)
    return false;
  int source = gl->GetUniformLocation(program, "image0"),
      op = gl->GetUniformLocation(program, "op"),
      param = gl->GetUniformLocation(program, "param"),
      ink = gl->GetUniformLocation(program, "ink");
  if (gl->GetError() || source < 0 || op < 0 || param < 0 || ink < 0)
    return false;
  gl->UseProgram(program);
  if (gl->GetError())
    return false;
  gl->Uniform1i(source, 0);
  gl->Uniform1i(op, (int)p->op);
  gl->Uniform4f(param, p->a, p->b, p->cx, p->cy);
  gl->Uniform4f(ink, p->red, p->green, p->blue, p->opacity);
  if (gl->GetError())
    return false;
  gl->DrawArrays(4, 0, 3);
  return gl->GetError() == 0;
}

#endif
#ifdef __cplusplus
}
#endif
#endif
