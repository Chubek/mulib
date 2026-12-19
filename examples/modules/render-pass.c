#define MULIB_IMPL_PARSEC
#define MULIB_IMPL_ARCHML
#define MULIB_IMPL_RENDER_PASS
#include "mulib-render-pass.h"
#include <assert.h>
int main(void) {
  static const char profile[] =
      "(archml 1 render-cpu\n (target render-cpu (bits 32) (endian little)\n   "
      "(default-features (ref feature rgba8) (ref feature scalar)))\n (feature "
      "rgba8)\n (feature scalar (requires (ref feature rgba8))))";
  mulib_archml_t *p = NULL;
  if (mulib_archml_parse(profile, sizeof profile - 1, NULL, &p, NULL) !=
      MULIB_ARCHML_OK)
    return 1;
  mulib_pass pass = {MULIB_PASS_INVERT, 0, 0, 0, 0, 0, 0, 0, 0};
  uint8_t in[4] = {1, 2, 3, 255}, out[4];
  if (!mulib_pass_run(p, &pass, 1, 1, in, 4, out, 4))
    return 1;
  assert(out[0] == 254);
  mulib_archml_destroy(p);
  return 0;
}
