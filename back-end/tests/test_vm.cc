#include <doctest/doctest.h>

#include <set>

#include "helpers.h"

static const char *CASO_VM = R"({
  "quantum": 2, "sobrecarga_contexto": 1, "custo_disco": 3, "seed": 42,
  "processos": [
    {"id": "P1", "chegada": 0, "execucao": 5, "deadline": 8,  "prioridade": 2, "num_paginas": 6},
    {"id": "P2", "chegada": 1, "execucao": 4, "deadline": 12, "prioridade": 1, "num_paginas": 4},
    {"id": "P3", "chegada": 3, "execucao": 6, "deadline": 14, "prioridade": 3, "num_paginas": 3}
  ]
})";

TEST_CASE("VM: ligada por padrão com custo_disco e num_paginas") {
  payload p = make_payload(CASO_VM);
  CHECK(p.cfg.vm);
  CHECK(p.cfg.frames == 7); // metade de 13 páginas, arredondada para cima
}

TEST_CASE("VM: a sequência de páginas não depende do algoritmo") {
  payload p = make_payload(CASO_VM);
  simulation_result fifo = simulate(p, FIFO);
  for (algorithms a : ALL_ALGORITHMS) {
    simulation_result r = simulate(p, a);
    for (size_t i = 0; i < r.procs.size(); i++) {
      CHECK(r.procs[i].page_refs == fifo.procs[i].page_refs);
    }
  }
}

TEST_CASE("VM: sequência de páginas fica dentro do processo e muda com o seed") {
  payload p = make_payload(CASO_VM);
  std::vector<int> refs = VirtualMemory::reference_string(p.processes[0], 0, 42);
  CHECK(refs.size() == 5);
  for (int page : refs) {
    CHECK(page >= 0);
    CHECK(page < 6);
  }
  CHECK(refs == VirtualMemory::reference_string(p.processes[0], 0, 42));

  bool differs = false;
  for (uint64_t seed = 1; seed < 20 && !differs; seed++) {
    differs = VirtualMemory::reference_string(p.processes[0], 0, seed) != refs;
  }
  CHECK(differs);
}

TEST_CASE("VM: com molduras de sobra só há faltas na primeira vez de cada página") {
  payload p = make_payload(CASO_VM);
  p.cfg.frames = 13;
  simulation_result r = simulate(p, FIFO);
  for (const process_runtime &pr : r.procs) {
    std::set<int> distinct(pr.page_refs.begin(), pr.page_refs.end());
    CHECK(pr.page_faults == static_cast<int>(distinct.size()));
  }
}

TEST_CASE("VM: page fault bloqueia o processo por custo_disco") {
  simulation_result r = simulate(make_payload(CASO_VM), FIFO);
  CHECK(r.page_faults > 0);
  for (const segment &b : r.blocked) {
    CHECK(b.end - b.start == 3);
  }
  // a espera inclui o tempo bloqueado: espera = turnaround - execucao
  metrics_report m = compute_metrics(r);
  for (const process_metrics &pm : m.processes) {
    CHECK(pm.waiting == pm.turnaround - pm.burst);
    CHECK(pm.waiting >= pm.blocked_time);
  }
}

TEST_CASE("VM: memória virtual não reduz o tempo total") {
  payload with = make_payload(CASO_VM);
  payload without = make_payload(CASO_VM);
  without.cfg.vm = false;
  for (algorithms a : ALL_ALGORITHMS) {
    CAPTURE(algorithm_name(a));
    CHECK(simulate(with, a).makespan >= simulate(without, a).makespan);
  }
}

TEST_CASE("VM: LRU e FIFO podem ser escolhidos") {
  payload lru = make_payload(CASO_VM);
  payload fifo = make_payload(CASO_VM);
  lru.cfg.frames = fifo.cfg.frames = 3;
  fifo.cfg.replacement = replacement_policy::FIFO;
  CHECK_NOTHROW(simulate(lru, RR));
  CHECK_NOTHROW(simulate(fifo, RR));
}

TEST_CASE("VM: molduras abaixo do número de processos com páginas é erro") {
  payload p = payload_from_json(nlohmann::json::parse(CASO_VM));
  p.cfg.frames = 2;
  CHECK_THROWS_AS(finalize_payload(p), payload_error);
}
