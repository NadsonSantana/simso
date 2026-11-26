#ifndef RNG_H
#define RNG_H

#include <cstdint>

// splitmix64: gera a mesma sequência em qualquer compilador e plataforma.
// (std::uniform_int_distribution não garante isso: GCC, Clang e MSVC
// produzem números diferentes para o mesmo seed)
class Rng {
public:
  explicit Rng(uint64_t seed) : state(seed) {}

  uint64_t next() {
    uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
  }

  // inteiro em [0, n); o viés do módulo é desprezível para n pequeno
  int below(int n) { return static_cast<int>(next() % static_cast<uint64_t>(n)); }

private:
  uint64_t state;
};

#endif
