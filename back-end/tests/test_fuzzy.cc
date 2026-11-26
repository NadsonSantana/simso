#include <doctest/doctest.h>

#include "helpers.h"
#include "schedulers/fuzzy.h"

TEST_CASE("Fuzzy: deadline apertado interrompe um processo folgado") {
  simulation_result r = simulate(make_payload(R"({
    "sobrecarga_contexto": 1,
    "processos": [
      {"id": "LONGO",   "chegada": 0, "execucao": 10, "deadline": 100, "prioridade": 3},
      {"id": "URGENTE", "chegada": 2, "execucao": 2,  "deadline": 5,   "prioridade": 3}
    ]
  })"),
                                 FUZZY);
  metrics_report m = compute_metrics(r);
  CHECK(m.processes[1].deadline_ok);
  CHECK(m.processes[1].finish == 5); // sobrecarga em [2,3), executa em [3,5)
  CHECK(m.processes[0].deadline_ok);
}

TEST_CASE("Fuzzy: urgência fica entre 0 e 1 e cresce quando a folga diminui") {
  payload p = make_payload(CASO_BASE);
  FuzzyScheduler f(p.cfg, p.processes);

  process_runtime a;
  a.spec = p.processes[0]; // deadline 8
  a.remaining = 5;

  double cedo = f.urgency(a, 0, true); // folga 3
  double tarde = f.urgency(a, 3, true); // folga 0
  CHECK(cedo >= 0.0);
  CHECK(tarde <= 1.0);
  CHECK(tarde > cedo);
}

TEST_CASE("Fuzzy: histerese cresce com a sobrecarga") {
  payload p = make_payload(CASO_BASE);
  p.cfg.context_overhead = 0;
  FuzzyScheduler sem(p.cfg, p.processes);
  p.cfg.context_overhead = 2;
  FuzzyScheduler com(p.cfg, p.processes);
  CHECK(com.hysteresis() > sem.hysteresis());
}

TEST_CASE("Fuzzy: perde menos deadlines que o FIFO no caso de deadlines") {
  payload p = make_payload(R"({
    "quantum": 3, "sobrecarga_contexto": 1,
    "processos": [
      {"id": "P1", "chegada": 0, "execucao": 8, "deadline": 30, "prioridade": 3},
      {"id": "P2", "chegada": 1, "execucao": 3, "deadline": 6,  "prioridade": 2},
      {"id": "P3", "chegada": 2, "execucao": 4, "deadline": 12, "prioridade": 1},
      {"id": "P4", "chegada": 4, "execucao": 2, "deadline": 9,  "prioridade": 4},
      {"id": "P5", "chegada": 6, "execucao": 5, "deadline": 16, "prioridade": 2}
    ]
  })");
  int fuzzy = compute_metrics(simulate(p, FUZZY)).global.deadline_misses;
  int fifo = compute_metrics(simulate(p, FIFO)).global.deadline_misses;
  CHECK(fuzzy < fifo);
}
