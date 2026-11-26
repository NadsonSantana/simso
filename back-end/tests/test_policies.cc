// Gantt esperado do caso base do enunciado (quantum=2, sobrecarga=1, cobrada em toda troca).
// Cada sequência foi conferida à mão; o raciocínio está em docs/<algoritmo>.md.
//   Pn = execução, Pn! = execução depois do deadline, S = sobrecarga, - = CPU ociosa

#include <doctest/doctest.h>

#include "helpers.h"

TEST_CASE("FIFO: caso base") {
  simulation_result r = simulate(make_payload(CASO_BASE), FIFO);
  CHECK(gantt::to_text(r) == "P1[0,5) S[5,6) P2[6,10) S[10,11) P3[11,13)");

  metrics_report m = compute_metrics(r);
  CHECK(m.processes[0].waiting == 0);
  CHECK(m.processes[1].waiting == 5);
  CHECK(m.processes[2].waiting == 8);
  CHECK(m.processes[0].turnaround == 5);
  CHECK(m.processes[1].turnaround == 9);
  CHECK(m.processes[2].turnaround == 10);
  CHECK(m.global.context_switches == 2);
  CHECK(m.global.preemptions == 0);
  CHECK(m.global.deadline_misses == 0);
  CHECK(m.global.makespan == 13);
}

TEST_CASE("SJF: caso base") {
  simulation_result r = simulate(make_payload(CASO_BASE), SJF);
  // em t=5, P3 (2) é mais curto que P2 (4); P2 termina em 13 e estoura o deadline 12
  CHECK(gantt::to_text(r) == "P1[0,5) S[5,6) P3[6,8) S[8,9) P2[9,12) P2![12,13)");

  metrics_report m = compute_metrics(r);
  CHECK_FALSE(m.processes[1].deadline_ok);
  CHECK(m.global.deadline_misses == 1);
}

TEST_CASE("RR: caso base") {
  simulation_result r = simulate(make_payload(CASO_BASE), RR);
  CHECK(gantt::to_text(r) ==
        "P1[0,2) S[2,3) P2[3,5) S[5,6) P1[6,8) S[8,9) P3[9,11) S[11,12) P2![12,14) S[14,15) P1![15,16)");

  metrics_report m = compute_metrics(r);
  CHECK(m.global.preemptions == 3);
  CHECK(m.global.context_switches == 5);
  CHECK(m.processes[0].starts == std::vector<int>{0, 6, 15});
}

TEST_CASE("Prioridade: caso base") {
  simulation_result r = simulate(make_payload(CASO_BASE), PRIO);
  // P2 (prioridade 1) chega em t=1 e interrompe P1
  CHECK(gantt::to_text(r) == "P1[0,1) S[1,2) P2[2,6) S[6,7) P1[7,8) P1![8,11) S[11,12) P3[12,14)");
  CHECK(r.preemptions == 1);
}

TEST_CASE("EDF: caso base") {
  // o deadline de P1 (8) é o mais próximo: ninguém o interrompe
  CHECK(gantt_of(CASO_BASE, EDF) == "P1[0,5) S[5,6) P2[6,10) S[10,11) P3[11,13)");
}

TEST_CASE("CFS-Sim: caso base") {
  simulation_result r = simulate(make_payload(CASO_BASE), CFS);
  CHECK(gantt::to_text(r) ==
        "P1[0,1) S[1,2) P2[2,3) S[3,4) P1[4,5) S[5,6) P2[6,7) S[7,8) P1![8,9) S[9,10) P2[10,11) S[11,12) "
        "P3[12,13) S[13,14) P1![14,15) S[15,16) P2![16,17) S[17,18) P3[18,19) S[19,20) P1![20,21)");
  CHECK(r.preemptions == 8);
}

TEST_CASE("Todos os algoritmos terminam o caso base") {
  for (algorithms a : ALL_ALGORITHMS) {
    CAPTURE(algorithm_name(a));
    simulation_result r = simulate(make_payload(CASO_BASE), a);
    for (const process_runtime &p : r.procs) {
      CHECK(p.state == proc_state::FINISHED);
      CHECK(p.remaining == 0);
    }
  }
}

TEST_CASE("Modo de sobrecarga 'preempcao': FIFO não paga sobrecarga") {
  payload p = make_payload(CASO_BASE);
  p.cfg.overhead = overhead_mode::ON_PREEMPT;
  simulation_result r = simulate(p, FIFO);
  CHECK(gantt::to_text(r) == "P1[0,5) P2[5,9) P3[9,11)");
  CHECK(r.context_switches == 2); // as trocas existem, só não custam tempo
  CHECK(r.overhead_time == 0);
}

TEST_CASE("RR: quantum esgotado sem ninguém na fila não gera troca") {
  simulation_result r = simulate(make_payload(R"({
    "quantum": 2, "sobrecarga_contexto": 1,
    "processos": [{"id": "A", "chegada": 0, "execucao": 5, "deadline": 10, "prioridade": 1}]
  })"),
                                 RR);
  CHECK(gantt::to_text(r) == "A[0,5)");
  CHECK(r.context_switches == 0);
  CHECK(r.preemptions == 0);
}
