#ifndef CFS_H
#define CFS_H

#include "policy.h"

// CFS-Sim: versão simplificada do Completely Fair Scheduler.
// Executa sempre o menor vruntime; vruntime += Δt × 1.25^(prioridade - 1).
class CFSScheduler : public ReadyListPolicy {
public:
  explicit CFSScheduler(int granularity);

  bool preemptive() const override { return true; }
  void on_arrival(process_runtime &p, int now) override;
  void on_tick(process_runtime &running, int now) override;
  bool should_preempt(process_runtime &running, int now) override;

  // peso da prioridade no crescimento do vruntime
  static double weight(int priority);

protected:
  bool before(const process_runtime &a, const process_runtime &b, int now) const override;

private:
  int granularity; // fatia_granular: Δt entre reavaliações
};

#endif
