#include "cfs.h"

#include <algorithm>
#include <cmath>

CFSScheduler::CFSScheduler(int granularity) : granularity(std::max(1, granularity)) {}

double CFSScheduler::weight(int priority) { return std::pow(1.25, priority - 1); }

void CFSScheduler::on_arrival(process_runtime &p, int now) {
  // regra 1: quando um processo chega, vruntime = tempo_atual
  p.vruntime = now;
  on_ready(p, now);
}

void CFSScheduler::on_tick(process_runtime &running, int /*now*/) {
  // regra 2: a cada unidade executada, o vruntime cresce conforme a prioridade.
  // Potências de 1.25 = 5/4 são exatas em double, então não há erro acumulado.
  running.vruntime += weight(running.spec.priority);
  running.slice_used++;
}

bool CFSScheduler::should_preempt(process_runtime &running, int now) {
  // regra 6: sem quantum fixo; a decisão é refeita a cada fatia granular
  if (running.slice_used < granularity) {
    return false;
  }
  running.slice_used = 0;

  // regra 5: preempção só quando outro tem vruntime estritamente menor
  process_runtime *best = peek(now);
  return best && best->vruntime < running.vruntime;
}

bool CFSScheduler::before(const process_runtime &a, const process_runtime &b, int /*now*/) const {
  // regra 3: menor vruntime primeiro
  if (a.vruntime != b.vruntime) {
    return a.vruntime < b.vruntime;
  }
  return arrival_order(a, b);
}
