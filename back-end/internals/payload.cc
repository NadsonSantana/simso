#include "payload.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <set>
#include <sstream>

using json = nlohmann::json;

static std::string lowercase(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
  return s;
}

// lê um inteiro; sem valor padrão (def == nullptr) o campo é obrigatório
static int read_int(const json &obj, const std::string &key, const std::string &path, const int *def, int min) {
  auto it = obj.find(key);
  if (it == obj.end() || it->is_null()) {
    if (def) {
      return *def;
    }
    throw payload_error(path + key + ": campo obrigatório ausente");
  }
  if (!it->is_number_integer()) {
    throw payload_error(path + key + ": deve ser um número inteiro");
  }

  int v = it->get<int>();
  if (v < min) {
    throw payload_error(path + key + ": deve ser >= " + std::to_string(min) + " (recebido " + std::to_string(v) + ")");
  }
  return v;
}

static std::string read_string(const json &obj, const std::string &key, const std::string &def) {
  auto it = obj.find(key);
  if (it == obj.end() || it->is_null()) {
    return def;
  }
  if (!it->is_string()) {
    throw payload_error(key + ": deve ser um texto");
  }
  return it->get<std::string>();
}

static process read_process(const json &j, size_t i) {
  std::string path = "processos[" + std::to_string(i) + "].";
  if (!j.is_object()) {
    throw payload_error("processos[" + std::to_string(i) + "]: deve ser um objeto");
  }

  process p;

  // o id pode vir como texto ("P1") ou número (1)
  auto id = j.find("id");
  if (id == j.end() || id->is_null()) {
    throw payload_error(path + "id: campo obrigatório ausente");
  } else if (id->is_string()) {
    p.id = id->get<std::string>();
  } else if (id->is_number_integer()) {
    p.id = std::to_string(id->get<long long>());
  } else {
    throw payload_error(path + "id: deve ser texto ou inteiro");
  }
  if (p.id.empty()) {
    throw payload_error(path + "id: não pode ser vazio");
  }

  int zero = 0;
  p.arrival = read_int(j, "chegada", path, nullptr, 0);
  p.burst = read_int(j, "execucao", path, nullptr, 1);
  p.deadline = read_int(j, "deadline", path, nullptr, 0);
  p.priority = read_int(j, "prioridade", path, nullptr, 1);
  p.num_pages = read_int(j, "num_paginas", path, &zero, 0);

  return p;
}

payload payload_from_json(const json &j) {
  if (!j.is_object()) {
    throw payload_error("a entrada deve ser um objeto JSON");
  }

  payload p;
  sim_config &c = p.cfg;

  int def;
  def = 2;
  c.quantum = read_int(j, "quantum", "", &def, 1);
  def = 1;
  c.context_overhead = read_int(j, "sobrecarga_contexto", "", &def, 0);
  def = 0;
  c.disk_cost = read_int(j, "custo_disco", "", &def, 0);
  def = 0;
  c.frames = read_int(j, "molduras", "", &def, 0);
  def = 1;
  c.cfs_granularity = read_int(j, "fatia_cfs", "", &def, 1);

  auto seed = j.find("seed");
  if (seed != j.end() && !seed->is_null()) {
    if (!seed->is_number_integer() || seed->get<long long>() < 0) {
      throw payload_error("seed: deve ser um inteiro >= 0");
    }
    c.seed = seed->get<uint64_t>();
  }

  std::string repl = lowercase(read_string(j, "substituicao", "lru"));
  if (repl == "lru") {
    c.replacement = replacement_policy::LRU;
  } else if (repl == "fifo") {
    c.replacement = replacement_policy::FIFO;
  } else {
    throw payload_error("substituicao: use \"LRU\" ou \"FIFO\"");
  }

  std::string mode = lowercase(read_string(j, "sobrecarga_modo", "troca"));
  if (mode == "troca") {
    c.overhead = overhead_mode::ON_SWITCH;
  } else if (mode == "preempcao") {
    c.overhead = overhead_mode::ON_PREEMPT;
  } else {
    throw payload_error("sobrecarga_modo: use \"troca\" ou \"preempcao\"");
  }

  std::string alg = read_string(j, "algoritmo", "");
  if (!alg.empty()) {
    if (!algorithm_from_string(alg, &p.algorithm)) {
      throw payload_error("algoritmo: desconhecido \"" + alg + "\"");
    }
    p.has_algorithm = true;
  }

  auto procs = j.find("processos");
  if (procs == j.end() || !procs->is_array() || procs->empty()) {
    throw payload_error("processos: deve ser uma lista com pelo menos um processo");
  }

  std::set<std::string> ids;
  for (size_t i = 0; i < procs->size(); i++) {
    process pc = read_process((*procs)[i], i);
    if (!ids.insert(pc.id).second) {
      throw payload_error("processos[" + std::to_string(i) + "].id: \"" + pc.id + "\" repetido");
    }
    p.processes.emplace_back(pc);
  }

  // memória virtual: ligada se pedida explicitamente ou, por padrão,
  // quando há custo de disco e algum processo declara páginas
  auto vm = j.find("memoria_virtual");
  if (vm != j.end() && !vm->is_null()) {
    if (!vm->is_boolean()) {
      throw payload_error("memoria_virtual: deve ser true ou false");
    }
    c.vm = vm->get<bool>();
  } else {
    bool has_pages = std::any_of(p.processes.begin(), p.processes.end(),
                                 [](const process &pc) { return pc.num_pages > 0; });
    c.vm = c.disk_cost > 0 && has_pages;
  }

  return p;
}

payload payload_from_file(const std::string &path) {
  std::ifstream in(path);
  if (!in) {
    throw payload_error("não foi possível abrir \"" + path + "\"");
  }

  json j;
  try {
    j = json::parse(in);
  } catch (const json::parse_error &e) {
    throw payload_error("JSON inválido em \"" + path + "\": " + e.what());
  }
  return payload_from_json(j);
}

void finalize_payload(payload &p) {
  sim_config &c = p.cfg;

  if (c.quantum < 1) {
    throw payload_error("quantum: deve ser >= 1");
  }
  if (c.context_overhead < 0) {
    throw payload_error("sobrecarga_contexto: deve ser >= 0");
  }
  if (c.disk_cost < 0) {
    throw payload_error("custo_disco: deve ser >= 0");
  }
  if (c.cfs_granularity < 1) {
    throw payload_error("fatia_cfs: deve ser >= 1");
  }

  if (!c.vm) {
    return;
  }

  int total_pages = 0;
  int with_pages = 0;
  for (const process &pc : p.processes) {
    total_pages += pc.num_pages;
    if (pc.num_pages > 0) {
      with_pages++;
    }
  }
  if (with_pages == 0) {
    throw payload_error("memoria_virtual: nenhum processo declara num_paginas");
  }

  // cada processo pode manter uma página fixada enquanto espera o disco;
  // com menos molduras que processos, a simulação pode travar
  if (c.frames == 0) {
    c.frames = std::max((total_pages + 1) / 2, with_pages);
  } else if (c.frames < with_pages) {
    throw payload_error("molduras: deve ser >= " + std::to_string(with_pages) +
                        " (número de processos com páginas), recebido " + std::to_string(c.frames));
  }
}
