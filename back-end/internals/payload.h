#ifndef PAYLOAD_H
#define PAYLOAD_H

#include <nlohmann/json.hpp>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "algorithms.h"
#include "process.h"

// quando a troca de contexto custa sobrecarga_contexto
enum class overhead_mode {
  ON_SWITCH,  // "troca": sempre que a CPU passa de um processo para outro (padrão)
  ON_PREEMPT, // "preempcao": só quando o processo que sai foi interrompido
};

enum class replacement_policy { LRU, FIFO };

struct sim_config {
  int quantum = 2;          // quantum (RR)
  int context_overhead = 1; // sobrecarga_contexto
  int disk_cost = 0;        // custo_disco: espera de um page fault
  uint64_t seed = 42;       // seed: sorteio das páginas acessadas
  bool vm = false;          // memória virtual ligada
  int frames = 0;           // molduras físicas (0 = automático)
  replacement_policy replacement = replacement_policy::LRU;
  overhead_mode overhead = overhead_mode::ON_SWITCH;
  int cfs_granularity = 1; // fatia_cfs: Δt entre reavaliações do CFS-Sim
};

struct payload {
  sim_config cfg;
  std::vector<process> processes;
  bool has_algorithm = false; // campo "algoritmo" opcional na entrada
  algorithms algorithm = FIFO;
};

// erro de entrada: a mensagem aponta o campo com problema
class payload_error : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

payload payload_from_json(const nlohmann::json &j);
payload payload_from_file(const std::string &path);

// valida a configuração e resolve os padrões que dependem dos processos
// (molduras automáticas). Chamar depois de aplicar as opções da linha de comando.
void finalize_payload(payload &p);

#endif
