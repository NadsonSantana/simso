#include "event_logger.h"

#include <chrono>
#include <cstdio>
#include <thread>

event_logger::event_logger(std::ostream *file, std::ostream *echo, int delay_ms)
    : file(file), echo(echo), delay_ms(delay_ms) {}

void event_logger::on_event(const sim_event &e, const std::vector<process_runtime> &procs) {
  if (!file && !echo) {
    return;
  }

  std::string ready = "[";
  for (size_t i = 0; i < e.ready.size(); i++) {
    ready += (i ? ", " : "") + procs[e.ready[i]].spec.id;
  }
  ready += "]";

  char head[96];
  std::snprintf(head, sizeof(head), "t=%4d  %-10s  %-6s", e.t, event_name(e.type),
                e.proc >= 0 ? procs[e.proc].spec.id.c_str() : "-");

  std::string line = std::string(head) + "  fila=" + ready;
  if (!e.detail.empty()) {
    line += "  " + e.detail;
  }

  if (file) {
    *file << line << "\n";
  }
  if (echo) {
    *echo << line << std::endl;
    if (delay_ms > 0) {
      std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
    }
  }
}
