#include <assert.h>
#include "../../src/net/TlsAdmissionPolicy.h"

int main() {
  assert(!tls_admission::canStart(48U * 1024U - 1U));
  assert(tls_admission::canStart(48U * 1024U));
  assert(tls_admission::canStart(64U * 1024U));
  assert(!tls_admission::canStart(0));
  return 0;
}
