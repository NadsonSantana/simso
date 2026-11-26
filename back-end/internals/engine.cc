#include "engine.h"

#include <algorithm>
#include <numeric>

#include "../schedulers/policy.h"

// limite de segurança contra entradas absurdas
static const int MAX_TIME = 10000000;

Simulator::Simulator(const payload &p, algorithms algorithm) {
  result.algorithm = algorithm;
  result.cfg = p.cfg;

  int n = static_cast<int>(p.processes.size());
  result.procs.reserve(n); // as políticas guardam ponteiros: o vetor não pode realocar
  for (int i = 0; i < n; i++) {
    process_runtime r;
    r.spec = p.processes[i];
    r.index = i;
    r.remaining = r.spec.burst;
    result.procs.push_back(r);
  }

  // ordem de chegada; empate pela posição na entrada
  arrivals.resize(n);
  std::iota(arrivals.begin(), arrivals.end(), 0);
  std::stable_sort(arrivals.begin(), arrivals.end(), [&](int a, int b) {
    return result.procs[a].spec.arrival < result.procs[b].spec.arrival;
  });

  if (p.cfg.vm) {
    memory = std::make_unique<VirtualMemory>(p.cfg.frames, p.cfg.replacement);
    for (process_runtime &r : result.procs) {
      r.page_refs = VirtualMemory::reference_string(r.spec, r.index, p.cfg.seed);
    }
  }

  policy = make_policy(algorithm, p.cfg, p.processes);
}

Simulator::~Simulator() = default;

bool Simulator::charges_overhead(exit_reason reason) const {
  if (result.cfg.overhead == overhead_mode::ON_SWITCH) {
    return true;
  }
  return reason == exit_reason::PREEMPTED;
}

void Simulator::admit() {
  while (next_arrival < arrivals.size()) {
    process_runtime &p = result.procs[arrivals[next_arrival]];
    if (p.spec.arrival > t) {
      break;
    }
    next_arrival++;

    p.state = proc_state::READY;
    p.ready_since = t;
    policy->on_arrival(p, t);
    log(event_type::ARRIVAL, p.index,
        "execucao=" + std::to_string(p.spec.burst) + " deadline=" + std::to_string(p.spec.deadline) +
            " prioridade=" + std::to_string(p.spec.priority));
  }
}

void Simulator::wake() {
  for (process_runtime &p : result.procs) {
    if (p.state == proc_state::BLOCKED && p.blocked_until <= t) {
      p.state = proc_state::READY;
      p.ready_since = t;
      policy->on_ready(p, t);
      log(event_type::PAGE_LOADED, p.index);
    }
  }
}

void Simulator::emit(slot_kind kind, int proc, bool late) {
  if (kind == slot_kind::IDLE) {
    result.idle_time++;
  } else if (kind == slot_kind::OVERHEAD) {
    result.overhead_time++;
  }

  // une com o trecho anterior quando é a continuação do mesmo estado
  if (!result.gantt.empty()) {
    segment &last = result.gantt.back();
    if (last.kind == kind && last.proc == proc && last.late == late && last.end == t) {
      last.end++;
      return;
    }
  }
  result.gantt.push_back(segment{t, t + 1, kind, proc, late});
}

void Simulator::log(event_type type, int proc, std::string detail) {
  sim_event e;
  e.t = t;
  e.type = type;
  e.proc = proc;
  e.detail = std::move(detail);
  for (const process_runtime *r : policy->ready_snapshot(t)) {
    e.ready.push_back(r->index);
  }

  result.events.push_back(e);
  if (sink) {
    sink->on_event(result.events.back(), result.procs);
  }
}

simulation_result Simulator::run(event_sink *s) {
  if (ran) {
    throw simulation_error("Simulator::run só pode ser chamado uma vez");
  }
  ran = true;
  sink = s;

  const sim_config &cfg = result.cfg;
  int n = static_cast<int>(result.procs.size());
  int finished = 0;

  process_runtime *running = nullptr; // processo na CPU
  process_runtime *prev = nullptr;    // último processo que saiu da CPU (nullptr após ociosidade)
  exit_reason prev_reason = exit_reason::NONE;

  while (finished < n) {
    if (t > MAX_TIME) {
      throw simulation_error("a simulação passou de " + std::to_string(MAX_TIME) + " u.t.");
    }

    admit();
    wake();

    // 1. preempção: a política decide se o processo atual deve sair
    if (running && policy->preemptive() && policy->should_preempt(*running, t)) {
      running->state = proc_state::READY;
      running->ready_since = t;
      policy->on_ready(*running, t);
      result.preemptions++;
      log(event_type::PREEMPT, running->index);

      prev = running;
      prev_reason = exit_reason::PREEMPTED;
      running = nullptr;
    }

    // 2. despacho
    if (!running) {
      process_runtime *next = policy->pick_next(t);

      // ninguém pronto: a CPU fica ociosa e o relógio avança
      if (!next) {
        if (!idle_logged) {
          log(event_type::IDLE, -1);
          idle_logged = true;
        }
        emit(slot_kind::IDLE, -1, false);
        prev = nullptr; // o próximo despacho parte da CPU vazia: sem troca de contexto
        prev_reason = exit_reason::NONE;
        t++;
        continue;
      }
      idle_logged = false;
      next->state = proc_state::RUNNING;

      // troca de contexto: a CPU passa direto de um processo para outro.
      // A sobrecarga, uma vez iniciada, vale para o processo já escolhido.
      std::string detail;
      if (prev && prev != next) {
        result.context_switches++;
        if (charges_overhead(prev_reason) && cfg.context_overhead > 0) {
          for (int i = 0; i < cfg.context_overhead; i++) {
            emit(slot_kind::OVERHEAD, next->index, false);
            t++;
            admit();
            wake();
          }
          detail = "após " + std::to_string(cfg.context_overhead) + " u.t. de sobrecarga";
        }
      }

      next->awaiting_start = true;
      policy->on_dispatch(*next, t);
      log(event_type::DISPATCH, next->index, detail);
      running = next;
    }

    // 3. memória virtual: a página desta unidade precisa estar carregada
    if (memory && !running->page_refs.empty()) {
      int page = running->page_refs[running->executed];
      if (!memory->resident(running->index, page)) {
        int victim_proc, victim_page;
        memory->load(running->index, page, &victim_proc, &victim_page);

        running->page_faults++;
        result.page_faults++;
        running->state = proc_state::BLOCKED;
        running->blocked_until = t + cfg.disk_cost;
        running->blocked_time += cfg.disk_cost;
        running->awaiting_start = false;
        if (cfg.disk_cost > 0) {
          result.blocked.push_back(segment{t, t + cfg.disk_cost, slot_kind::BLOCKED, running->index, false});
        }

        std::string detail = "pagina " + std::to_string(page) + ", disco ate t=" + std::to_string(t + cfg.disk_cost);
        if (victim_proc >= 0) {
          detail += ", substituiu " + result.procs[victim_proc].spec.id + ":p" + std::to_string(victim_page);
        }
        log(event_type::PAGE_FAULT, running->index, detail);

        prev = running;
        prev_reason = exit_reason::BLOCKED;
        running = nullptr;
        continue; // a CPU fica livre no mesmo instante
      }
      memory->touch(running->index, page);
    }

    // 4. executa uma unidade de tempo
    if (running->awaiting_start) {
      running->starts.push_back(t);
      running->awaiting_start = false;
    }
    emit(slot_kind::RUN, running->index, t >= running->spec.deadline);
    running->remaining--;
    running->executed++;
    policy->on_tick(*running, t);
    t++;

    if (running->remaining == 0) {
      running->state = proc_state::FINISHED;
      running->finish = t;
      finished++;
      if (memory) {
        memory->release(running->index);
      }

      log(event_type::FINISH, running->index, "termino=" + std::to_string(t));
      if (t > running->spec.deadline) {
        log(event_type::DEADLINE_MISS, running->index,
            "deadline=" + std::to_string(running->spec.deadline) + " termino=" + std::to_string(t));
      }

      prev = running;
      prev_reason = exit_reason::FINISHED;
      running = nullptr;
    }
  }

  result.makespan = t;
  return std::move(result);
}
