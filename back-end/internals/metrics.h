#ifndef METRICS_H
#define METRICS_H

#include <string>
#include <vector>

#include "engine.h"

struct process_metrics {
  std::string id;
  int arrival = 0, burst = 0, deadline = 0, priority = 0;
  std::vector<int> starts; // inicio(s)
  int finish = 0;          // termino
  int turnaround = 0;      // termino - chegada
  int waiting = 0;         // turnaround - execucao (inclui o tempo esperando o disco)
  int response = 0;        // primeiro inicio - chegada
  bool deadline_ok = true; // termino <= deadline
  int page_faults = 0;
  int blocked_time = 0;
};

struct global_metrics {
  int n = 0;
  int makespan = 0;
  double avg_turnaround = 0, avg_waiting = 0, avg_response = 0;
  double throughput = 0;    // processos concluídos por u.t.
  double idle_pct = 0;      // (ociosa + sobrecarga) / tempo total: regra 3 do PDF
  double pure_idle_pct = 0; // só CPU sem processo
  double overhead_pct = 0;  // só sobrecarga de contexto
  int context_switches = 0;
  int preemptions = 0;
  int deadline_misses = 0;
  int page_faults = 0;
};

struct metrics_report {
  std::vector<process_metrics> processes;
  global_metrics global;
};

metrics_report compute_metrics(const simulation_result &r);

#endif
