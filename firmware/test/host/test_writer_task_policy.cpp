#include <assert.h>
#include "../../src/protocol/WriterTaskPolicy.h"
int main() {
  assert(!writer_task_policy::shouldRun(false));
  assert(writer_task_policy::shouldRun(true));
  return 0;
}
