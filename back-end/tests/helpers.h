#ifndef TEST_HELPERS_H
#define TEST_HELPERS_H

#include <nlohmann/json.hpp>

#include <string>

#include "internals/engine.h"
#include "internals/metrics.h"
#include "internals/payload.h"
#include "output/gantt.h"

// caso base do enunciado (sem memória virtual)
inline const char *CASO_BASE = R"({
  "quantum": 2, "sobrecarga_contexto": 1,
  "processos": [
    {"id": "P1", "chegada": 0, "execucao": 5, "deadline": 8,  "prioridade": 2},
    {"id": "P2", "chegada": 1, "execucao": 4, "deadline": 12, "prioridade": 1},
    {"id": "P3", "chegada": 3, "execucao": 2, "deadline": 20, "prioridade": 3}
  ]
})";

inline payload make_payload(const std::string &text) {
  payload p = payload_from_json(nlohmann::json::parse(text));
  finalize_payload(p);
  return p;
}

inline simulation_result simulate(const payload &p, algorithms a) {
  Simulator sim(p, a);
  return sim.run();
}

inline std::string gantt_of(const std::string &text, algorithms a) {
  return gantt::to_text(simulate(make_payload(text), a));
}

#endif
