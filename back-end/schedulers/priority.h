#ifndef PRIORITY_H
#define PRIORITY_H

#include "policy.h"

// Prioridades tradicional: preemptivo, 1 = maior prioridade
class PriorityScheduler : public ReadyListPolicy {
public:
  bool preemptive() const override { return true; }
  bool should_preempt(process_runtime &running, int now) override;

protected:
  bool before(const process_runtime &a, const process_runtime &b, int now) const override;
};

#endif
