/** @file mulib-render-pass.h
 * @brief ArchML dispatch and paired scalar and GLSL ES 3.00 rendering passes.
 */
#ifndef MULIB_RENDER_PASS_H
#define MULIB_RENDER_PASS_H
#include "mulib-archml.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>
typedef enum {
  MULIB_PASS_COPY,
  MULIB_PASS_INVERT,
  MULIB_PASS_GRAY,
  MULIB_PASS_THRESHOLD,
  MULIB_PASS_SATURATE,
  MULIB_PASS_CONTRAST,
  MULIB_PASS_EXPOSE,
  MULIB_PASS_REINHARD,
  MULIB_PASS_GAMMA,
  MULIB_PASS_PREMULTIPLY,
  MULIB_PASS_UNPREMULTIPLY,
  MULIB_PASS_POSTERIZE,
  MULIB_PASS_SOLARIZE,
  MULIB_PASS_TINT,
  MULIB_PASS_SCREEN,
  MULIB_PASS_OVERLAY,
  MULIB_PASS_SOFTMASK,
  MULIB_PASS_BOX,
  MULIB_PASS_GAUSS,
  MULIB_PASS_SHARPEN,
  MULIB_PASS_LAPLACE,
  MULIB_PASS_SOBEL,
  MULIB_PASS_EMBOSS,
  MULIB_PASS_DILATE,
  MULIB_PASS_ERODE,
  MULIB_PASS_MIRROR_X,
  MULIB_PASS_MIRROR_Y,
  MULIB_PASS_DISK,
  MULIB_PASS_RING,
  MULIB_PASS_BOX_FILL,
  MULIB_PASS_DIAMOND,
  MULIB_PASS_CAPSULE,
  MULIB_PASS_CROSS,
  MULIB_PASS_SPHERE,
  MULIB_PASS_COUNT
} mulib_pass_op;
typedef struct {
  mulib_pass_op op;
  float a, b, cx, cy, red, green, blue, opacity;
} mulib_pass;
typedef enum {
  MULIB_PASS_INVALID,
  MULIB_PASS_CPU,
  MULIB_PASS_GLES
} mulib_pass_backend;
/** Resolve exactly one supported backend from the target default features. */
mulib_pass_backend mulib_pass_device(const mulib_archml_t *profile);
/** Check finite parameters, RGBA ranges and operation-specific bounds. */
bool mulib_pass_valid(const mulib_pass *p);
/** Transform separate, tightly packed RGBA8 spans. Capacities are bytes. */
bool mulib_pass_run(const mulib_archml_t *profile, const mulib_pass *p,
                    int width, int height, const uint8_t *src,
                    size_t input_bytes, uint8_t *dst, size_t output_bytes);
/** Return immutable vertex and fragment sources for a GLES target. */
bool mulib_pass_shaders(const mulib_archml_t *profile, const char **vertex,
                        const char **fragment);

#ifdef MULIB_IMPL_RENDER_PASS
#include <string.h>
mulib_pass_backend mulib_pass_device(const mulib_archml_t *profile) {
  if (!profile)
    return MULIB_PASS_INVALID;
  const mulib_archml_node_t *target = mulib_archml_at(profile, "target", 0);
  const mulib_archml_node_t *list =
      mulib_archml_property(target, "default-features");
  const char *names[64];
  size_t count = 0;
  for (const mulib_archml_node_t *n = mulib_archml_child(list, 1); n;
       n = n->next) {
    const mulib_archml_node_t *id = mulib_archml_child(n, 2);
    if (!id || !id->text || count == 64)
      return MULIB_PASS_INVALID;
    names[count++] = id->text;
  }
  bool cpu = mulib_archml_enabled(
                 profile, mulib_archml_find(profile, "feature", "scalar"),
                 names, count) == 1;
  bool gpu = mulib_archml_enabled(
                 profile, mulib_archml_find(profile, "feature", "gles3"), names,
                 count) == 1;
  if (cpu == gpu || mulib_archml_enabled(
                        profile, mulib_archml_find(profile, "feature", "rgba8"),
                        names, count) != 1)
    return MULIB_PASS_INVALID;
  return cpu ? MULIB_PASS_CPU : MULIB_PASS_GLES;
}
static float mulib_pass_sat(float x) { return fminf(1, fmaxf(0, x)); }
bool mulib_pass_valid(const mulib_pass *p) {
  if (!p || (unsigned)p->op >= MULIB_PASS_COUNT ||
      !(fabsf(p->a) <= 65536 && fabsf(p->b) <= 65536 && fabsf(p->cx) <= 65536 &&
        fabsf(p->cy) <= 65536))
    return false;
  if (!(p->red >= 0 && p->red <= 1 && p->green >= 0 && p->green <= 1 &&
        p->blue >= 0 && p->blue <= 1 && p->opacity >= 0 && p->opacity <= 1))
    return false;
  if (p->op == MULIB_PASS_EXPOSE)
    return fabsf(p->a) <= 64;
  if (p->op == MULIB_PASS_POSTERIZE)
    return p->a >= 1 && floorf(p->a) == p->a;
  if (p->op == MULIB_PASS_GAMMA || p->op == MULIB_PASS_SPHERE)
    return p->a >= 0.0001f;
  return p->op < MULIB_PASS_DISK || (p->a >= 0 && p->b >= 0);
}
static float mulib_pass_channel(mulib_pass_op op, float x, float t, float alpha,
                                float l, float a, float b, float opacity,
                                float dx, float dy, float n, float s, float e,
                                float w, float nw, float ne, float sw, float se,
                                float mx, float my) {
  float r = sqrtf(dx * dx + dy * dy), h = fmaxf(fabsf(dx) - a, 0);
  float gx = ne + 2 * e + se - nw - 2 * w - sw,
        gy = sw + 2 * s + se - nw - 2 * n - ne;
  switch (op) {
  case MULIB_PASS_COPY:
    return x;
  case MULIB_PASS_INVERT:
    return 1.0f - x;
  case MULIB_PASS_GRAY:
    return l;
  case MULIB_PASS_THRESHOLD:
    return l >= a ? 1.0f : 0.0f;
  case MULIB_PASS_SATURATE:
    return l + (x - l) * a;
  case MULIB_PASS_CONTRAST:
    return (x - 0.5f) * a + 0.5f;
  case MULIB_PASS_EXPOSE:
    return x * exp2f(a);
  case MULIB_PASS_REINHARD:
    return x / (1.0f + x);
  case MULIB_PASS_GAMMA:
    return powf(x, a);
  case MULIB_PASS_PREMULTIPLY:
    return x * alpha;
  case MULIB_PASS_UNPREMULTIPLY:
    return alpha > 0.0f ? x / alpha : 0.0f;
  case MULIB_PASS_POSTERIZE:
    return floorf(x * a + 0.5f) / a;
  case MULIB_PASS_SOLARIZE:
    return x > a ? 1.0f - x : x;
  case MULIB_PASS_TINT:
    return x * t;
  case MULIB_PASS_SCREEN:
    return 1.0f - (1.0f - x) * (1.0f - t);
  case MULIB_PASS_OVERLAY:
    return x < 0.5f ? 2.0f * x * t : 1.0f - 2.0f * (1.0f - x) * (1.0f - t);
  case MULIB_PASS_SOFTMASK:
    return x * (1.0f - mulib_pass_sat(r * a));
  case MULIB_PASS_BOX:
    return (x + n + s + e + w + nw + ne + sw + se) / 9.0f;
  case MULIB_PASS_GAUSS:
    return (4.0f * x + 2.0f * (n + s + e + w) + nw + ne + sw + se) / 16.0f;
  case MULIB_PASS_SHARPEN:
    return x + a * (4.0f * x - n - s - e - w);
  case MULIB_PASS_LAPLACE:
    return fabsf(4.0f * x - n - s - e - w);
  case MULIB_PASS_SOBEL:
    return sqrtf(gx * gx + gy * gy) * 0.25f;
  case MULIB_PASS_EMBOSS:
    return 0.5f + (se - nw) * a;
  case MULIB_PASS_DILATE:
    return fmaxf(x, fmaxf(fmaxf(n, s), fmaxf(e, w)));
  case MULIB_PASS_ERODE:
    return fminf(x, fminf(fminf(n, s), fminf(e, w)));
  case MULIB_PASS_MIRROR_X:
    return mx;
  case MULIB_PASS_MIRROR_Y:
    return my;
  case MULIB_PASS_DISK:
    return x + (t - x) * mulib_pass_sat(0.5f + (a - r)) * opacity;
  case MULIB_PASS_RING:
    return x + (t - x) * mulib_pass_sat(0.5f + (b - fabsf(r - a))) * opacity;
  case MULIB_PASS_BOX_FILL:
    return x +
           (t - x) *
               mulib_pass_sat(0.5f + (fminf(a - fabsf(dx), b - fabsf(dy)))) *
               opacity;
  case MULIB_PASS_DIAMOND:
    return x + (t - x) * mulib_pass_sat(0.5f + (a - fabsf(dx) - fabsf(dy))) *
                   opacity;
  case MULIB_PASS_CAPSULE:
    return x + (t - x) * mulib_pass_sat(0.5f + (b - sqrtf(h * h + dy * dy))) *
                   opacity;
  case MULIB_PASS_CROSS:
    return x + (t - x) *
                   mulib_pass_sat(
                       0.5f + (fmaxf(fminf(a - fabsf(dx), b - fabsf(dy)),
                                     fminf(a - fabsf(dy), b - fabsf(dx))))) *
                   opacity;
  case MULIB_PASS_SPHERE:
    return x + (t * sqrtf(fmaxf(0.0f, 1.0f - (r / a) * (r / a))) - x) *
                   mulib_pass_sat(0.5f + (a - r)) * opacity;
  default:
    return x;
  }
}
bool mulib_pass_run(const mulib_archml_t *profile, const mulib_pass *p,
                    int width, int height, const uint8_t *src,
                    size_t input_bytes, uint8_t *dst, size_t output_bytes) {
  if (!mulib_pass_valid(p) || mulib_pass_device(profile) != MULIB_PASS_CPU ||
      !src || !dst || width <= 0 || height <= 0 || width > 65536 ||
      height > 65536 || (size_t)height > SIZE_MAX / 4 / (size_t)width)
    return false;
  size_t stride = 4 * (size_t)width, len = stride * (size_t)height;
  uintptr_t u = (uintptr_t)src, v = (uintptr_t)dst;
  if (len > input_bytes || len > output_bytes || (u > v ? u - v : v - u) < len)
    return false;
  float tint[3] = {p->red, p->green, p->blue};
  for (int j = 0; j < height; j++)
    for (int i = 0; i < width; i++) {
      size_t row = j * stride, up = j ? row - stride : row,
             down = j + 1 < height ? row + stride : row;
      size_t col = 4 * (size_t)i, left = i ? col - 4 : col,
             right = i + 1 < width ? col + 4 : col;
      const uint8_t *q = src + row + col;
      float l = (0.2126f * q[0] + 0.7152f * q[1] + 0.0722f * q[2]) / 255;
      size_t mirror_x = row + stride - 4 - col,
             mirror_y = len - stride - row + col;
      for (size_t k = 0; k < 3; k++) {
#define MULIB_PASS_FETCH(y, x) (src[(y) + (x) + k] / 255.0f)
        float value = mulib_pass_channel(
            p->op, q[k] / 255.0f, tint[k], q[3] / 255.0f, l, p->a, p->b,
            p->opacity, i + 0.5f - p->cx, j + 0.5f - p->cy,
            MULIB_PASS_FETCH(up, col), MULIB_PASS_FETCH(down, col),
            MULIB_PASS_FETCH(row, right), MULIB_PASS_FETCH(row, left),
            MULIB_PASS_FETCH(up, left), MULIB_PASS_FETCH(up, right),
            MULIB_PASS_FETCH(down, left), MULIB_PASS_FETCH(down, right),
            src[mirror_x + k] / 255.0f, src[mirror_y + k] / 255.0f);
#undef MULIB_PASS_FETCH
        dst[row + col + k] = (uint8_t)(255 * mulib_pass_sat(value) + 0.5f);
      }
      dst[row + col + 3] = src[(p->op == MULIB_PASS_MIRROR_X   ? mirror_x
                                : p->op == MULIB_PASS_MIRROR_Y ? mirror_y
                                                               : row + col) +
                               3];
    }
  return true;
}
bool mulib_pass_shaders(const mulib_archml_t *profile, const char **vertex,
                        const char **fragment) {
  if (!vertex || !fragment || vertex == fragment ||
      mulib_pass_device(profile) != MULIB_PASS_GLES)
    return false;
  *vertex = "#version 300 es\nvoid "
            "main(){gl_Position=vec4(gl_VertexID==1?3.0:-1.0,gl_VertexID==2?3."
            "0:-1.0,0.0,1.0);}";
  *fragment =
      "#version 300 es\n"
      "precision highp float;\n"
      "precision highp int;\n"
      "uniform highp sampler2D image0;\n"
      "uniform int op;\n"
      "uniform vec4 param, ink;\n"
      "out vec4 color;\n"
      "float clamp01(float x){return clamp(x,0.0,1.0);}\n"
      "vec4 atPixel(ivec2 p){return "
      "texelFetch(image0,clamp(p,ivec2(0),textureSize(image0,0)-1),0);}\n"
      "float channel(int k){\n"
      " ivec2 p=ivec2(gl_FragCoord.xy),m=textureSize(image0,0)-1-p;\n"
      " vec4 q=atPixel(p);\n"
      " float "
      "x=q[k],t=ink[k],alpha=q.a,l=dot(q.rgb,vec3(0.2126,0.7152,0.0722));\n"
      " float "
      "a=param.x,b=param.y,opacity=ink.a,dx=gl_FragCoord.x-param.z,dy=gl_"
      "FragCoord.y-param.w;\n"
      " float r=sqrt(dx*dx+dy*dy),h=max(abs(dx)-a,0.0);\n"
      " float mx=atPixel(ivec2(m.x,p.y))[k],my=atPixel(ivec2(p.x,m.y))[k];\n"
      " float n=atPixel(p+ivec2(0,-1))[k],s=atPixel(p+ivec2(0,1))[k];\n"
      " float e=atPixel(p+ivec2(1,0))[k],w=atPixel(p+ivec2(-1,0))[k];\n"
      " float ne=atPixel(p+ivec2(1,-1))[k],nw=atPixel(p+ivec2(-1,-1))[k];\n"
      " float se=atPixel(p+ivec2(1,1))[k],sw=atPixel(p+ivec2(-1,1))[k];\n"
      " float gx=ne+2.0*e+se-nw-2.0*w-sw,gy=sw+2.0*s+se-nw-2.0*n-ne;\n"
      " switch(op){\n"
      "case 0: return x;\n"
      "case 1: return 1.0-x;\n"
      "case 2: return l;\n"
      "case 3: return l>=a?1.0:0.0;\n"
      "case 4: return l+(x-l)*a;\n"
      "case 5: return (x-0.5)*a+0.5;\n"
      "case 6: return x*exp2(a);\n"
      "case 7: return x/(1.0+x);\n"
      "case 8: return pow(x,a);\n"
      "case 9: return x*alpha;\n"
      "case 10: return alpha>0.0?x/alpha:0.0;\n"
      "case 11: return floor(x*a+0.5)/a;\n"
      "case 12: return x>a?1.0-x:x;\n"
      "case 13: return x*t;\n"
      "case 14: return 1.0-(1.0-x)*(1.0-t);\n"
      "case 15: return x<0.5?2.0*x*t:1.0-2.0*(1.0-x)*(1.0-t);\n"
      "case 16: return x*(1.0-clamp01(r*a));\n"
      "case 17: return (x+n+s+e+w+nw+ne+sw+se)/9.0;\n"
      "case 18: return (4.0*x+2.0*(n+s+e+w)+nw+ne+sw+se)/16.0;\n"
      "case 19: return x+a*(4.0*x-n-s-e-w);\n"
      "case 20: return abs(4.0*x-n-s-e-w);\n"
      "case 21: return sqrt(gx*gx+gy*gy)*0.25;\n"
      "case 22: return 0.5+(se-nw)*a;\n"
      "case 23: return max(x,max(max(n,s),max(e,w)));\n"
      "case 24: return min(x,min(min(n,s),min(e,w)));\n"
      "case 25: return mx;\n"
      "case 26: return my;\n"
      "case 27: return x+(t-x)*clamp01(0.5+(a-r))*opacity;\n"
      "case 28: return x+(t-x)*clamp01(0.5+(b-abs(r-a)))*opacity;\n"
      "case 29: return "
      "x+(t-x)*clamp01(0.5+(min(a-abs(dx),b-abs(dy))))*opacity;\n"
      "case 30: return x+(t-x)*clamp01(0.5+(a-abs(dx)-abs(dy)))*opacity;\n"
      "case 31: return x+(t-x)*clamp01(0.5+(b-sqrt(h*h+dy*dy)))*opacity;\n"
      "case 32: return "
      "x+(t-x)*clamp01(0.5+(max(min(a-abs(dx),b-abs(dy)),min(a-abs(dy),b-abs("
      "dx)))))*opacity;\n"
      "case 33: return "
      "x+(t*sqrt(max(0.0,1.0-(r/a)*(r/a)))-x)*clamp01(0.5+(a-r))*opacity;\n"
      " default:return x;\n"
      " }\n"
      "}\n"
      "void main(){\n"
      " ivec2 p=ivec2(gl_FragCoord.xy),m=textureSize(image0,0)-1-p;\n"
      " if(op==25)p.x=m.x;\n"
      " if(op==26)p.y=m.y;\n"
      " color=vec4(channel(0),channel(1),channel(2),atPixel(p).a);\n"
      "}\n";
  return true;
}
#endif
#ifdef __cplusplus
}
#endif
#endif
