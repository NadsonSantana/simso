#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <algorithm>
#include <array>
#include <cctype>
#include <string>

// manter esse arquivo sincronizado com
// "front-end/src/algorithmTypes.ts" (quando a interface web for portada)
//
typedef enum { FIFO = 0, SJF, RR, PRIO, EDF, CFS, FUZZY } algorithms;

inline constexpr std::array<algorithms, 7> ALL_ALGORITHMS = {FIFO, SJF, RR, PRIO, EDF, CFS, FUZZY};

inline const char *algorithm_name(algorithms a) {
  switch (a) {
  case FIFO:
    return "FIFO";
  case SJF:
    return "SJF";
  case RR:
    return "RR";
  case PRIO:
    return "PRIO";
  case EDF:
    return "EDF";
  case CFS:
    return "CFS";
  case FUZZY:
    return "FUZZY";
  }
  return "?";
}

// aceita os nomes curtos e alguns apelidos (fcfs, prioridade, autoral...)
inline bool algorithm_from_string(std::string s, algorithms *out) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });

  if (s == "fifo" || s == "fcfs") {
    *out = FIFO;
  } else if (s == "sjf") {
    *out = SJF;
  } else if (s == "rr" || s == "round-robin") {
    *out = RR;
  } else if (s == "prio" || s == "prioridade" || s == "priority") {
    *out = PRIO;
  } else if (s == "edf") {
    *out = EDF;
  } else if (s == "cfs" || s == "cfs-sim") {
    *out = CFS;
  } else if (s == "fuzzy" || s == "autoral" || s == "custom") {
    *out = FUZZY;
  } else {
    return false;
  }
  return true;
}

#endif
