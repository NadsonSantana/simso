#ifndef FUZZY_H
#define FUZZY_H

#include <vector>

#include "policy.h"

// Autoral: escalonador por lógica fuzzy (Sugeno de ordem zero).
// Combina folga até o deadline, tempo restante, prioridade e espera
// numa nota de urgência entre 0 e 1; executa a maior nota.
class FuzzyScheduler : public ReadyListPolicy {
public:
  FuzzyScheduler(const sim_config &cfg, const std::vector<process> &processes);

  bool preemptive() const override { return true; }
  bool should_preempt(process_runtime &running, int now) override;

  // nota de urgência; waiting = false para o processo que está na CPU
  double urgency(const process_runtime &p, int now, bool waiting) const;

  double hysteresis() const { return margin; }

protected:
  bool before(const process_runtime &a, const process_runtime &b, int now) const override;

private:
  double scale;     // escala de tempo: execução média dos processos
  double max_burst; // maior tempo de execução (normaliza o restante)
  int min_priority, max_priority;
  double margin; // vantagem mínima para interromper (cresce com a sobrecarga)
};

#endif
