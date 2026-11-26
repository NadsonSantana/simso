#include <doctest/doctest.h>

#include "helpers.h"
#include "schedulers/cfs.h"

TEST_CASE("CFS-Sim: peso 1.25^(prioridade - 1)") {
  CHECK(CFSScheduler::weight(1) == 1.0);
  CHECK(CFSScheduler::weight(2) == 1.25);
  CHECK(CFSScheduler::weight(3) == 1.5625);
}

TEST_CASE("CFS-Sim: vruntime final de cada processo") {
  simulation_result r = simulate(make_payload(CASO_BASE), CFS);
  // vruntime = chegada + execucao × peso (exato em double: potências de 5/4)
  CHECK(r.procs[0].vruntime == 0 + 5 * 1.25);
  CHECK(r.procs[1].vruntime == 1 + 4 * 1.0);
  CHECK(r.procs[2].vruntime == 3 + 2 * 1.5625);
}

TEST_CASE("CFS-Sim: prioridade melhor recebe mais CPU") {
  // A e B chegam juntos e executam 10 cada; B tem prioridade pior
  simulation_result r = simulate(make_payload(R"({
    "sobrecarga_contexto": 0,
    "processos": [
      {"id": "A", "chegada": 0, "execucao": 10, "deadline": 100, "prioridade": 1},
      {"id": "B", "chegada": 0, "execucao": 10, "deadline": 100, "prioridade": 4}
    ]
  })"),
                                 CFS);
  // A termina antes porque seu vruntime cresce mais devagar
  CHECK(r.procs[0].finish < r.procs[1].finish);
}

TEST_CASE("CFS-Sim: empate de vruntime não interrompe") {
  simulation_result r = simulate(make_payload(R"({
    "sobrecarga_contexto": 1,
    "processos": [
      {"id": "A", "chegada": 0, "execucao": 3, "deadline": 100, "prioridade": 1},
      {"id": "B", "chegada": 1, "execucao": 1, "deadline": 100, "prioridade": 1}
    ]
  })"),
                                 CFS);
  // t=1: A tem vruntime 1 e B chega com vruntime 1 -> empate, A continua
  CHECK(gantt::to_text(r).rfind("A[0,2)", 0) == 0);
}

TEST_CASE("CFS-Sim: fatia_cfs maior reduz as trocas") {
  payload fine = make_payload(CASO_BASE);
  payload coarse = make_payload(CASO_BASE);
  coarse.cfg.cfs_granularity = 3;
  CHECK(simulate(coarse, CFS).context_switches < simulate(fine, CFS).context_switches);
}
