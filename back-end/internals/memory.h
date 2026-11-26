#ifndef MEMORY_H
#define MEMORY_H

#include <cstdint>
#include <vector>

#include "payload.h"
#include "process.h"

// porcentagem de acessos que ficam na mesma página ou na vizinha
static const int LOCALITY_PERCENT = 80;

// memória física com molduras compartilhadas por todos os processos,
// paginação por demanda e substituição LRU (ou FIFO)
class VirtualMemory {
public:
  VirtualMemory(int frames, replacement_policy policy);

  // sequência de páginas acessadas pelo processo, uma por unidade de execução.
  // É gerada antes da simulação, então todos os algoritmos veem os mesmos acessos.
  static std::vector<int> reference_string(const process &p, int index, uint64_t seed);

  bool resident(int proc, int page) const;

  // registra o uso de uma página carregada e libera sua fixação
  void touch(int proc, int page);

  // carrega a página (fixada até o dono executar com ela);
  // devolve em evicted_* a página substituída, ou -1
  void load(int proc, int page, int *evicted_proc, int *evicted_page);

  // libera as molduras de um processo que terminou
  void release(int proc);

  int frames() const { return static_cast<int>(table.size()); }

private:
  struct frame {
    int owner = -1;
    int page = -1;
    uint64_t last_use = 0;  // LRU
    uint64_t loaded_at = 0; // FIFO
    bool pinned = false;
  };

  int find(int proc, int page) const;

  std::vector<frame> table;
  replacement_policy policy;
  uint64_t clock = 0; // contador lógico de acessos (desempate exato)
};

#endif
