#ifndef ENGINE_H
#define ENGINE_H

#include <memory>
#include <string>
#include <vector>

#include "handling.h"
#include "memory.h"
#include "payload.h"
#include "process.h"

class SchedulingPolicy;

struct simulation_result {
  algorithms algorithm = FIFO;
  sim_config cfg;
  std::vector<process_runtime> procs;
  std::vector<segment> gantt;   // linha da CPU: RUN, OVERHEAD e IDLE, sem buracos
  std::vector<segment> blocked; // esperas pelo disco (BLOCKED), por processo
  std::vector<sim_event> events;
  int makespan = 0;
  int idle_time = 0;
  int overhead_time = 0;
  int context_switches = 0;
  int preemptions = 0;
  int page_faults = 0;
};

// recebe cada evento no momento em que acontece (log e modo passo a passo)
class event_sink {
public:
  virtual ~event_sink() = default;
  virtual void on_event(const sim_event &e, const std::vector<process_runtime> &procs) = 0;
};

// motor único: controla o relógio, as chegadas, a sobrecarga, a ociosidade
// e a memória virtual. A política só decide quem executa e quando interromper.
class Simulator {
public:
  Simulator(const payload &p, algorithms algorithm);
  ~Simulator();

  // executa a simulação inteira; só pode ser chamado uma vez
  simulation_result run(event_sink *sink = nullptr);

private:
  enum class exit_reason { NONE, PREEMPTED, BLOCKED, FINISHED };

  void admit(); // processos que chegam em t entram na fila de prontos
  void wake();  // processos cuja página chegou voltam para a fila
  void emit(slot_kind kind, int proc, bool late);
  void log(event_type type, int proc, std::string detail = "");
  bool charges_overhead(exit_reason reason) const;

  simulation_result result;
  std::vector<int> arrivals; // índices ordenados por (chegada, posição)
  size_t next_arrival = 0;
  std::unique_ptr<SchedulingPolicy> policy;
  std::unique_ptr<VirtualMemory> memory;
  event_sink *sink = nullptr;
  int t = 0;
  bool idle_logged = false;
  bool ran = false;
};

#endif
