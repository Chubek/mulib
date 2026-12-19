#define MULIB_IMPL_DRM
#define MULIB_IMPL_KMS_PRESENT
#include "mulib-kms-present.h"
#include <assert.h>
int main(void) {
  mulib_kms_queue q = {9, 11, 12, 45};
  if (!mulib_kms_complete(&q, 45))
    return 1;
  assert(q.front == 12 && q.back == 11 && !q.pending);
  return 0;
}
