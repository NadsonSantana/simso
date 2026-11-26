#ifndef SJF_H
#define SJF_H

#include "policy.h"

// SJF: não preemptivo, escolhe o menor tempo de execução entre os prontos
class SJFScheduler : public ReadyListPolicy {
public:
  bool preemptive() const override { return false; }

protected:
  bool before(const process_runtime &a, const process_runtime &b, int now) const override;
};

#endif
