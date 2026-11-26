#ifndef PROCESS_H
#define PROCESS_H

#include <string>
#include <vector>

// processo como descrito na entrada (não muda durante a simulação)
struct process {
  std::string id;    // identificador único (ex.: "P1")
  int arrival = 0;   // chegada: instante absoluto de chegada
  int burst = 0;     // execucao: tempo total de CPU
  int priority = 1;  // prioridade: 1 = maior prioridade
  int deadline = 0;  // deadline: instante absoluto máximo desejado
  int num_pages = 0; // num_paginas: páginas de memória virtual (bônus)
};

enum class proc_state { NOT_ARRIVED, READY, RUNNING, BLOCKED, FINISHED };

// estado de um processo durante a simulação
struct process_runtime {
  process spec;
  int index = 0;     // posição na entrada (usada no desempate determinístico)
  int remaining = 0; // tempo de CPU que ainda falta
  int executed = 0;  // tempo de CPU já usado
  proc_state state = proc_state::NOT_ARRIVED;

  int ready_since = 0;         // instante em que entrou na fila de prontos pela última vez
  int slice_used = 0;          // unidades usadas na fatia atual (RR, CFS)
  double vruntime = 0.0;       // tempo virtual (CFS-Sim)
  bool awaiting_start = false; // despachado, mas ainda não executou nesta fatia

  int blocked_until = -1;     // fim da espera pelo disco (memória virtual)
  std::vector<int> page_refs; // página acessada em cada unidade de execução

  std::vector<int> starts; // inicio(s): instante de cada (re)início na CPU
  int finish = -1;         // termino
  int page_faults = 0;
  int blocked_time = 0; // tempo total esperando o disco
};

#endif
