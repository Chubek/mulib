#define MULIB_IMPL_KMS_FORMATS
#include "mulib-kms-formats.h"
#include <assert.h>
int main(void) {
  uint32_t words[] = {1, 0, 1, 24, 1, 32, 42, 0, 0, 0, 0, 0, 0, 0};
  uint64_t mask = 1;
  memcpy(words + 8, &mask, 8);
  mulib_kms_format want = {42, 0}, got;
  if (mulib_kms_choose(words, sizeof words, &want, 1, &got) != 1)
    return 1;
  assert(got.fourcc == 42);
  return 0;
}
