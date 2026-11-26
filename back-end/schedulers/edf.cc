#include "edf.h"

bool EDFScheduler::before(const process_runtime &a, const process_runtime &b, int /*now*/) const {
  if (a.spec.deadline != b.spec.deadline) {
    return a.spec.deadline < b.spec.deadline;
  }
  return arrival_order(a, b);
}

bool EDFScheduler::should_preempt(process_runtime &running, int now) {
  // só interrompe por deadline estritamente mais próximo
  process_runtime *best = peek(now);
  return best && best->spec.deadline < running.spec.deadline;
}
