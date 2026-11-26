#include "rr.h"

#include <algorithm>

RRScheduler::RRScheduler(int quantum) : quantum(std::max(1, quantum)) {}

void RRScheduler::on_ready(process_runtime &p, int /*now*/) {
  // chegadas, preemptados e quem volta do disco entram no fim da fila.
  // O motor admite as chegadas de t antes de decidir a preempção em t,
  // então quem chega no mesmo instante fica na frente de quem perdeu a CPU.
  queue.push_back(&p);
}

process_runtime *RRScheduler::pick_next(int /*now*/) {
  if (queue.empty()) {
    return nullptr;
  }
  process_runtime *p = queue.front();
  queue.pop_front();
  return p;
}

bool RRScheduler::should_preempt(process_runtime &running, int /*now*/) {
  if (running.slice_used < quantum) {
    return false;
  }
  // quantum esgotado sem ninguém esperando: ganha um novo quantum,
  // sem troca de contexto (e sem sobrecarga)
  if (queue.empty()) {
    running.slice_used = 0;
    return false;
  }
  return true;
}

std::vector<const process_runtime *> RRScheduler::ready_snapshot(int /*now*/) const {
  return std::vector<const process_runtime *>(queue.begin(), queue.end());
}
