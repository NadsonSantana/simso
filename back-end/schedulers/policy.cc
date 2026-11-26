#include "policy.h"

#include <algorithm>

#include "../internals/handling.h"
#include "cfs.h"
#include "edf.h"
#include "fifo.h"
#include "fuzzy.h"
#include "priority.h"
#include "rr.h"
#include "sjf.h"

void ReadyListPolicy::on_ready(process_runtime &p, int /*now*/) { ready.push_back(&p); }

process_runtime *ReadyListPolicy::peek(int now) const {
  process_runtime *best = nullptr;
  for (process_runtime *c : ready) {
    if (!best || before(*c, *best, now)) {
      best = c;
    }
  }
  return best;
}

process_runtime *ReadyListPolicy::pick_next(int now) {
  process_runtime *best = peek(now);
  if (best) {
    ready.erase(std::find(ready.begin(), ready.end(), best));
  }
  return best;
}

std::vector<const process_runtime *> ReadyListPolicy::ready_snapshot(int now) const {
  std::vector<const process_runtime *> v(ready.begin(), ready.end());
  std::stable_sort(v.begin(), v.end(),
                   [&](const process_runtime *a, const process_runtime *b) { return before(*a, *b, now); });
  return v;
}

std::unique_ptr<SchedulingPolicy> make_policy(algorithms algorithm, const sim_config &cfg,
                                              const std::vector<process> &processes) {
  // redireciona para o algoritmo certo
  switch (algorithm) {
  case algorithms::FIFO:
    return std::make_unique<FIFOScheduler>();
  case algorithms::SJF:
    return std::make_unique<SJFScheduler>();
  case algorithms::RR:
    return std::make_unique<RRScheduler>(cfg.quantum);
  case algorithms::PRIO:
    return std::make_unique<PriorityScheduler>();
  case algorithms::EDF:
    return std::make_unique<EDFScheduler>();
  case algorithms::CFS:
    return std::make_unique<CFSScheduler>(cfg.cfs_granularity);
  case algorithms::FUZZY:
    return std::make_unique<FuzzyScheduler>(cfg, processes);
  }
  throw simulation_error("algoritmo desconhecido");
}
