#ifndef RR_H
#define RR_H

#include <deque>

#include "policy.h"

// Round-Robin: preemptivo, fila circular com quantum fixo
class RRScheduler : public SchedulingPolicy {
public:
  explicit RRScheduler(int quantum);

  bool preemptive() const override { return true; }
  void on_ready(process_runtime &p, int now) override;
  process_runtime *pick_next(int now) override;
  bool should_preempt(process_runtime &running, int now) override;
  std::vector<const process_runtime *> ready_snapshot(int now) const override;

private:
  int quantum;
  std::deque<process_runtime *> queue;
};

#endif
