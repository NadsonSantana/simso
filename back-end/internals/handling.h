#ifndef HANDLING_H
#define HANDLING_H

#include <stdexcept>
#include <string>
#include <vector>

enum class slot_kind { RUN, OVERHEAD, IDLE, BLOCKED };

// trecho contínuo do Gantt no intervalo [start, end)
struct segment {
  int start = 0;
  int end = 0;
  slot_kind kind = slot_kind::IDLE;
  int proc = -1;     // índice do processo (em OVERHEAD, o processo que vai entrar na CPU)
  bool late = false; // execução depois do deadline (cinza no Gantt)
};

enum class event_type { ARRIVAL, DISPATCH, PREEMPT, FINISH, DEADLINE_MISS, PAGE_FAULT, PAGE_LOADED, IDLE };

struct sim_event {
  int t = 0;
  event_type type = event_type::IDLE;
  int proc = -1;
  std::string detail;
  std::vector<int> ready; // fila de prontos no momento do evento, na ordem de escolha
};

inline const char *event_name(event_type e) {
  switch (e) {
  case event_type::ARRIVAL:
    return "CHEGADA";
  case event_type::DISPATCH:
    return "DESPACHO";
  case event_type::PREEMPT:
    return "PREEMPCAO";
  case event_type::FINISH:
    return "TERMINO";
  case event_type::DEADLINE_MISS:
    return "ESTOURO";
  case event_type::PAGE_FAULT:
    return "PAGE_FAULT";
  case event_type::PAGE_LOADED:
    return "PAGINA_OK";
  case event_type::IDLE:
    return "OCIOSA";
  }
  return "?";
}

// erro interno da simulação (estado impossível, limite de tempo...)
class simulation_error : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

#endif
