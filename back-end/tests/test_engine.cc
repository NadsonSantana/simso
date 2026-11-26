#include <doctest/doctest.h>

#include <map>

#include "helpers.h"
#include "internals/rng.h"

static const char *CASO_OCIOSIDADE = R"({
  "quantum": 2, "sobrecarga_contexto": 1,
  "processos": [
    {"id": "P1", "chegada": 0,  "execucao": 2, "deadline": 5,  "prioridade": 2},
    {"id": "P2", "chegada": 5,  "execucao": 3, "deadline": 10, "prioridade": 1},
    {"id": "P3", "chegada": 12, "execucao": 1, "deadline": 15, "prioridade": 3},
    {"id": "P4", "chegada": 13, "execucao": 4, "deadline": 22, "prioridade": 1}
  ]
})";

TEST_CASE("CPU ociosa: o relógio avança até a próxima chegada") {
  simulation_result r = simulate(make_payload(CASO_OCIOSIDADE), FIFO);
  // depois da ociosidade não há troca de contexto; entre P3 e P4 há
  CHECK(gantt::to_text(r) == "P1[0,2) -[2,5) P2[5,8) -[8,12) P3[12,13) S[13,14) P4[14,18)");

  metrics_report m = compute_metrics(r);
  CHECK(r.idle_time == 7);
  CHECK(r.overhead_time == 1);
  CHECK(m.global.idle_pct == doctest::Approx(100.0 * 8 / 18));
  CHECK(m.global.pure_idle_pct == doctest::Approx(100.0 * 7 / 18));
  CHECK(m.global.throughput == doctest::Approx(4.0 / 18));
  CHECK(m.global.context_switches == 1);
}

TEST_CASE("Processo que chega depois de t=0 e executa uma unidade") {
  // regressão do repositório de referência: término calculado como 0
  simulation_result r = simulate(make_payload(R"({
    "processos": [{"id": "A", "chegada": 3, "execucao": 1, "deadline": 4, "prioridade": 1}]
  })"),
                                 FIFO);
  metrics_report m = compute_metrics(r);
  CHECK(m.processes[0].finish == 4);
  CHECK(m.processes[0].starts == std::vector<int>{3});
  CHECK(m.processes[0].turnaround == 1);
  CHECK(m.processes[0].waiting == 0);
  CHECK(m.processes[0].deadline_ok);
}

TEST_CASE("Execução depois do deadline fica marcada (cinza)") {
  simulation_result r = simulate(make_payload(R"({
    "processos": [{"id": "A", "chegada": 0, "execucao": 4, "deadline": 2, "prioridade": 1}]
  })"),
                                 FIFO);
  CHECK(gantt::to_text(r) == "A[0,2) A![2,4)");
  CHECK_FALSE(compute_metrics(r).processes[0].deadline_ok);
}

TEST_CASE("Sobrecarga zero ainda conta as trocas de contexto") {
  payload p = make_payload(CASO_BASE);
  p.cfg.context_overhead = 0;
  simulation_result r = simulate(p, RR);
  CHECK(r.overhead_time == 0);
  CHECK(r.context_switches > 0);
}

// gera casos aleatórios (determinísticos) e confere invariantes em todos os algoritmos
static std::string random_case(uint64_t seed, bool vm) {
  Rng rng(seed);
  int n = 2 + rng.below(6);
  std::string s = "{\"quantum\": " + std::to_string(1 + rng.below(4)) +
                  ", \"sobrecarga_contexto\": " + std::to_string(rng.below(3)) +
                  ", \"custo_disco\": " + std::to_string(vm ? 1 + rng.below(4) : 0) +
                  ", \"seed\": " + std::to_string(seed) + ", \"processos\": [";
  for (int i = 0; i < n; i++) {
    int arrival = rng.below(15);
    int burst = 1 + rng.below(8);
    s += std::string(i ? "," : "") + "{\"id\": \"P" + std::to_string(i + 1) + "\", \"chegada\": " +
         std::to_string(arrival) + ", \"execucao\": " + std::to_string(burst) +
         ", \"deadline\": " + std::to_string(arrival + burst + rng.below(15)) +
         ", \"prioridade\": " + std::to_string(1 + rng.below(5)) +
         ", \"num_paginas\": " + std::to_string(vm ? 1 + rng.below(6) : 0) + "}";
  }
  return s + "]}";
}

TEST_CASE("Invariantes em casos aleatórios") {
  for (uint64_t seed = 1; seed <= 60; seed++) {
    for (bool vm : {false, true}) {
      payload p = make_payload(random_case(seed, vm));
      for (algorithms a : ALL_ALGORITHMS) {
        CAPTURE(seed);
        CAPTURE(vm);
        CAPTURE(algorithm_name(a));
        simulation_result r = simulate(p, a);

        // a linha da CPU cobre [0, makespan) sem buracos
        int t = 0;
        std::map<int, int> ran;
        for (const segment &s : r.gantt) {
          CHECK(s.start == t);
          CHECK(s.end > s.start);
          t = s.end;
          if (s.kind == slot_kind::RUN) {
            ran[s.proc] += s.end - s.start;
            // ninguém executa antes de chegar
            CHECK(s.start >= r.procs[s.proc].spec.arrival);
          }
        }
        CHECK(t == r.makespan);

        // cada processo recebe exatamente o seu tempo de execução
        metrics_report m = compute_metrics(r);
        for (size_t i = 0; i < r.procs.size(); i++) {
          CHECK(ran[static_cast<int>(i)] == r.procs[i].spec.burst);
          CHECK(m.processes[i].waiting >= 0);
          CHECK(m.processes[i].waiting == m.processes[i].turnaround - m.processes[i].burst);
          CHECK(m.processes[i].finish <= r.makespan);
          CHECK_FALSE(m.processes[i].starts.empty());
        }

        // sem sobrecarga cobrada em vão: cada trecho de sobrecarga é uma troca
        if (p.cfg.context_overhead > 0) {
          CHECK(r.overhead_time == r.context_switches * p.cfg.context_overhead);
        }
      }
    }
  }
}

TEST_CASE("A mesma entrada gera exatamente a mesma saída") {
  payload p = make_payload(random_case(7, true));
  for (algorithms a : ALL_ALGORITHMS) {
    CAPTURE(algorithm_name(a));
    CHECK(gantt::to_text(simulate(p, a)) == gantt::to_text(simulate(p, a)));
  }
}
