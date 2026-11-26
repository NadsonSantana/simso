#ifndef POLICY_H
#define POLICY_H

#include <memory>
#include <vector>

#include "../internals/algorithms.h"
#include "../internals/payload.h"
#include "../internals/process.h"

// Uma política só decide: quem executa e quando interromper.
// Relógio, sobrecarga, ociosidade e memória virtual ficam no motor (engine.cc).
class SchedulingPolicy {
public:
  virtual ~SchedulingPolicy() = default;

  virtual bool preemptive() const = 0;

  // processo chegou ao sistema (padrão: entra na fila de prontos)
  virtual void on_arrival(process_runtime &p, int now) { on_ready(p, now); }

  // processo (re)entra na fila de prontos: chegada, preempção ou volta do disco
  virtual void on_ready(process_runtime &p, int now) = 0;

  // retira e devolve o próximo a executar (nullptr se a fila está vazia)
  virtual process_runtime *pick_next(int now) = 0;

  // processo recebeu a CPU
  virtual void on_dispatch(process_runtime &p, int /*now*/) { p.slice_used = 0; }

  // chamado depois de cada unidade executada pelo processo na CPU
  virtual void on_tick(process_runtime &running, int /*now*/) { running.slice_used++; }

  // true se o processo na CPU deve sair agora (só para políticas preemptivas)
  virtual bool should_preempt(process_runtime & /*running*/, int /*now*/) { return false; }

  // fila de prontos na ordem em que os processos seriam escolhidos (para o log)
  virtual std::vector<const process_runtime *> ready_snapshot(int now) const = 0;
};

// Fila de prontos genérica: escolhe sempre o processo que vem primeiro segundo before().
// FIFO, SJF, Prioridade, EDF, CFS-Sim e Fuzzy só mudam o critério de ordenação.
class ReadyListPolicy : public SchedulingPolicy {
public:
  void on_ready(process_runtime &p, int now) override;
  process_runtime *pick_next(int now) override;
  std::vector<const process_runtime *> ready_snapshot(int now) const override;

protected:
  // true se a deve executar antes de b no instante now (ordem estrita e total)
  virtual bool before(const process_runtime &a, const process_runtime &b, int now) const = 0;

  // melhor candidato, sem retirá-lo da fila
  process_runtime *peek(int now) const;

  std::vector<process_runtime *> ready;
};

// desempate determinístico: chegada e, depois, a posição na entrada
inline bool arrival_order(const process_runtime &a, const process_runtime &b) {
  if (a.spec.arrival != b.spec.arrival) {
    return a.spec.arrival < b.spec.arrival;
  }
  return a.index < b.index;
}

std::unique_ptr<SchedulingPolicy> make_policy(algorithms algorithm, const sim_config &cfg,
                                              const std::vector<process> &processes);

#endif
