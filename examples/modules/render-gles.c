#define MULIB_IMPL_PARSEC
#define MULIB_IMPL_ARCHML
#define MULIB_IMPL_RENDER_PASS
#define MULIB_IMPL_RENDER_GLES
#include "mulib-render-gles.h"
#include <assert.h>
int main(void) {
  static const char profile[] =
      "(archml 1 render-gles\n (target render-gles (bits 32) (endian little)\n "
      "  (default-features (ref feature rgba8) (ref feature gles3)))\n "
      "(feature rgba8)\n (feature gles3 (requires (ref feature rgba8))))";
  mulib_archml_t *p = NULL;
  if (mulib_archml_parse(profile, sizeof profile - 1, NULL, &p, NULL) !=
      MULIB_ARCHML_OK)
    return 1;
  const char *v, *f;
  if (!mulib_pass_shaders(p, &v, &f))
    return 1;
  assert(*v && *f);
  mulib_archml_destroy(p);
  return 0;
}
