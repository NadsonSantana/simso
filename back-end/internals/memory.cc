#include "memory.h"

#include "handling.h"
#include "rng.h"

VirtualMemory::VirtualMemory(int frames, replacement_policy policy) : table(frames), policy(policy) {
  if (frames <= 0) {
    throw simulation_error("memória virtual sem molduras (chame finalize_payload antes de simular)");
  }
}

std::vector<int> VirtualMemory::reference_string(const process &p, int index, uint64_t seed) {
  std::vector<int> refs;
  if (p.num_pages <= 0) {
    return refs;
  }

  // cada processo tem sua própria sequência, derivada do seed e da posição na entrada
  Rng rng(seed ^ (0x9E3779B97F4A7C15ULL * static_cast<uint64_t>(index + 1)));

  int current = rng.below(p.num_pages);
  refs.reserve(p.burst);
  for (int i = 0; i < p.burst; i++) {
    if (i > 0) {
      if (rng.below(100) < LOCALITY_PERCENT) {
        // localidade: mesma página ou uma vizinha
        int step = rng.below(3) - 1;
        current = (current + step + p.num_pages) % p.num_pages;
      } else {
        current = rng.below(p.num_pages);
      }
    }
    refs.push_back(current);
  }
  return refs;
}

int VirtualMemory::find(int proc, int page) const {
  for (size_t i = 0; i < table.size(); i++) {
    if (table[i].owner == proc && table[i].page == page) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

bool VirtualMemory::resident(int proc, int page) const { return find(proc, page) >= 0; }

void VirtualMemory::touch(int proc, int page) {
  int i = find(proc, page);
  if (i < 0) {
    return;
  }
  table[i].last_use = ++clock;
  table[i].pinned = false;
}

void VirtualMemory::load(int proc, int page, int *evicted_proc, int *evicted_page) {
  *evicted_proc = -1;
  *evicted_page = -1;

  // 1. moldura livre
  int slot = -1;
  for (size_t i = 0; i < table.size(); i++) {
    if (table[i].owner < 0) {
      slot = static_cast<int>(i);
      break;
    }
  }

  // 2. vítima: a usada há mais tempo (LRU) ou a carregada há mais tempo (FIFO),
  //    nunca uma página fixada esperando o dono executar
  if (slot < 0) {
    auto key = [this](const frame &f) { return policy == replacement_policy::LRU ? f.last_use : f.loaded_at; };
    for (size_t i = 0; i < table.size(); i++) {
      if (table[i].pinned) {
        continue;
      }
      if (slot < 0 || key(table[i]) < key(table[slot])) {
        slot = static_cast<int>(i);
      }
    }
  }

  if (slot < 0) {
    throw simulation_error("todas as molduras estão fixadas; aumente o número de molduras");
  }

  if (table[slot].owner >= 0) {
    *evicted_proc = table[slot].owner;
    *evicted_page = table[slot].page;
  }

  clock++;
  table[slot] = frame{proc, page, clock, clock, true};
}

void VirtualMemory::release(int proc) {
  for (frame &f : table) {
    if (f.owner == proc) {
      f = frame{};
    }
  }
}
