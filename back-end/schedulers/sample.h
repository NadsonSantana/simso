#ifndef SAMPLE_H
#define SAMPLE_H

#include "policy.h"

// modelo comentado para criar um novo escalonador (não está ligado ao make_policy)
class SampleScheduler : public ReadyListPolicy {
public:
  bool preemptive() const override { return true; }
  bool should_preempt(process_runtime &running, int now) override;

protected:
  bool before(const process_runtime &a, const process_runtime &b, int now) const override;
};

#endif
