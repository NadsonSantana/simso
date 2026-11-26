#include "priority.h"

bool PriorityScheduler::before(const process_runtime &a, const process_runtime &b, int /*now*/) const {
  if (a.spec.priority != b.spec.priority) {
    return a.spec.priority < b.spec.priority; // número menor = prioridade maior
  }
  return arrival_order(a, b);
}

bool PriorityScheduler::should_preempt(process_runtime &running, int now) {
  // só interrompe por prioridade estritamente maior (empate não troca)
  process_runtime *best = peek(now);
  return best && best->spec.priority < running.spec.priority;
}
