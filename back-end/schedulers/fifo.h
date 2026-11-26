#ifndef FIFO_H
#define FIFO_H

#include "policy.h"

// FIFO / FCFS: não preemptivo, executa na ordem de chegada
class FIFOScheduler : public ReadyListPolicy {
public:
  bool preemptive() const override { return false; }

protected:
  bool before(const process_runtime &a, const process_runtime &b, int now) const override;
};

#endif
