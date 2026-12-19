#define MULIB_IMPL_KMS_PIPELINE
#include "mulib-kms-pipeline.h"
#include <assert.h>
int main(void) {
  mulib_kms_route route = {1, 2, 3, 4, 5, 1920, 1080};
  if (mulib_kms_configure(-1, &route, false) != -1)
    return 1;
  assert(errno == EBADF || errno == ENOTSUP);
  return 0;
}
