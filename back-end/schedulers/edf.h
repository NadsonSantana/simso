#ifndef EDF_H
#define EDF_H

#include "policy.h"

// EDF: preemptivo, executa o processo com o deadline absoluto mais próximo
class EDFScheduler : public ReadyListPolicy {
public:
  bool preemptive() const override { return true; }
  bool should_preempt(process_runtime &running, int now) override;

protected:
  bool before(const process_runtime &a, const process_runtime &b, int now) const override;
};

#endif
