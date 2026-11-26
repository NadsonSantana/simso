#ifndef EVENT_LOGGER_H
#define EVENT_LOGGER_H

#include <ostream>

#include "../internals/engine.h"

// escreve cada evento em --log e, no modo passo a passo (--delay), também no
// terminal, com uma pausa entre eventos
class event_logger : public event_sink {
public:
  event_logger(std::ostream *file, std::ostream *echo, int delay_ms);
  void on_event(const sim_event &e, const std::vector<process_runtime> &procs) override;

private:
  std::ostream *file;
  std::ostream *echo;
  int delay_ms;
};

#endif
