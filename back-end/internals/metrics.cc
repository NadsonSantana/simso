#include "metrics.h"

metrics_report compute_metrics(const simulation_result &r) {
  metrics_report m;
  global_metrics &g = m.global;

  g.n = static_cast<int>(r.procs.size());
  g.makespan = r.makespan;

  for (const process_runtime &p : r.procs) {
    process_metrics pm;
    pm.id = p.spec.id;
    pm.arrival = p.spec.arrival;
    pm.burst = p.spec.burst;
    pm.deadline = p.spec.deadline;
    pm.priority = p.spec.priority;
    pm.starts = p.starts;
    pm.finish = p.finish;
    pm.turnaround = p.finish - p.spec.arrival;
    pm.waiting = pm.turnaround - p.spec.burst;
    pm.response = p.starts.empty() ? 0 : p.starts.front() - p.spec.arrival;
    pm.deadline_ok = p.finish <= p.spec.deadline;
    pm.page_faults = p.page_faults;
    pm.blocked_time = p.blocked_time;

    g.avg_turnaround += pm.turnaround;
    g.avg_waiting += pm.waiting;
    g.avg_response += pm.response;
    if (!pm.deadline_ok) {
      g.deadline_misses++;
    }
    m.processes.emplace_back(pm);
  }

  if (g.n > 0) {
    g.avg_turnaround /= g.n;
    g.avg_waiting /= g.n;
    g.avg_response /= g.n;
  }

  if (g.makespan > 0) {
    g.throughput = static_cast<double>(g.n) / g.makespan;
    g.pure_idle_pct = 100.0 * r.idle_time / g.makespan;
    g.overhead_pct = 100.0 * r.overhead_time / g.makespan;
    g.idle_pct = g.pure_idle_pct + g.overhead_pct;
  }

  g.context_switches = r.context_switches;
  g.preemptions = r.preemptions;
  g.page_faults = r.page_faults;

  return m;
}
