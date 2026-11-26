#include "report.h"

#include <algorithm>
#include <cstdio>
#include <string>

namespace report {

static std::string fmt(double v, int precision) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.*f", precision, v);
  return buf;
}

static std::string join(const std::vector<int> &v, const char *sep) {
  std::string s;
  for (size_t i = 0; i < v.size(); i++) {
    if (i) {
      s += sep;
    }
    s += std::to_string(v[i]);
  }
  return s;
}

// largura visível de um texto UTF-8 (acentos ocupam uma coluna)
static size_t display_width(const std::string &s) {
  size_t n = 0;
  for (unsigned char c : s) {
    if ((c & 0xC0) != 0x80) {
      n++;
    }
  }
  return n;
}

static void print_grid(std::ostream &out, const std::vector<std::string> &header,
                       const std::vector<std::vector<std::string>> &rows, size_t footer_rows = 0) {
  std::vector<size_t> width(header.size());
  for (size_t c = 0; c < header.size(); c++) {
    width[c] = display_width(header[c]);
    for (const auto &row : rows) {
      width[c] = std::max(width[c], display_width(row[c]));
    }
  }

  // primeira coluna à esquerda, números à direita
  auto line = [&](const std::vector<std::string> &cells) {
    for (size_t c = 0; c < cells.size(); c++) {
      std::string pad(width[c] - display_width(cells[c]), ' ');
      out << (c ? "  " : "") << (c == 0 ? cells[c] + pad : pad + cells[c]);
    }
    out << "\n";
  };
  auto rule = [&]() {
    for (size_t c = 0; c < width.size(); c++) {
      out << (c ? "  " : "") << std::string(width[c], '-');
    }
    out << "\n";
  };

  line(header);
  rule();
  for (size_t i = 0; i < rows.size(); i++) {
    if (footer_rows && i == rows.size() - footer_rows) {
      rule();
    }
    line(rows[i]);
  }
}

void print_table(std::ostream &out, const simulation_result &r, const metrics_report &m) {
  bool vm = r.cfg.vm;
  std::vector<std::string> header = {"id",      "chegada", "execucao", "deadline",   "prioridade", "inicio(s)",
                                     "termino", "espera",  "turnaround", "resposta", "deadline_ok?"};
  if (vm) {
    header.push_back("page_faults");
    header.push_back("bloqueado");
  }

  std::vector<std::vector<std::string>> rows;
  for (const process_metrics &p : m.processes) {
    std::vector<std::string> row = {p.id,
                                    std::to_string(p.arrival),
                                    std::to_string(p.burst),
                                    std::to_string(p.deadline),
                                    std::to_string(p.priority),
                                    join(p.starts, ","),
                                    std::to_string(p.finish),
                                    std::to_string(p.waiting),
                                    std::to_string(p.turnaround),
                                    std::to_string(p.response),
                                    p.deadline_ok ? "sim" : "ESTOUROU"};
    if (vm) {
      row.push_back(std::to_string(p.page_faults));
      row.push_back(std::to_string(p.blocked_time));
    }
    rows.push_back(row);
  }

  const global_metrics &g = m.global;
  std::vector<std::string> avg = {"média", "", "", "", "", "", "", fmt(g.avg_waiting, 2), fmt(g.avg_turnaround, 2),
                                  fmt(g.avg_response, 2), std::to_string(g.n - g.deadline_misses) + "/" + std::to_string(g.n)};
  if (vm) {
    avg.push_back(std::to_string(g.page_faults));
    avg.push_back("");
  }
  rows.push_back(avg);

  print_grid(out, header, rows, 1);
}

void print_summary(std::ostream &out, const simulation_result &r, const metrics_report &m) {
  const global_metrics &g = m.global;
  out << "Resumo (" << algorithm_name(r.algorithm) << ")\n";
  out << "  tempo total ............ " << g.makespan << " u.t.\n";
  out << "  espera média ........... " << fmt(g.avg_waiting, 2) << "\n";
  out << "  turnaround médio ....... " << fmt(g.avg_turnaround, 2) << "\n";
  out << "  resposta média ......... " << fmt(g.avg_response, 2) << "\n";
  out << "  throughput ............. " << fmt(g.throughput, 3) << " processos/u.t.\n";
  out << "  CPU ociosa ............. " << fmt(g.idle_pct, 1) << "%  (sem processo " << fmt(g.pure_idle_pct, 1)
      << "% + sobrecarga " << fmt(g.overhead_pct, 1) << "%)\n";
  out << "  trocas de contexto ..... " << g.context_switches << "\n";
  out << "  preempções ............. " << g.preemptions << "\n";
  out << "  deadlines perdidos ..... " << g.deadline_misses << " de " << g.n << "\n";
  if (r.cfg.vm) {
    out << "  page faults ............ " << g.page_faults << "  (" << r.cfg.frames << " molduras, "
        << (r.cfg.replacement == replacement_policy::LRU ? "LRU" : "FIFO") << ", custo_disco="
        << r.cfg.disk_cost << ")\n";
  }
}

void print_comparison(std::ostream &out, const runs &all) {
  bool vm = !all.empty() && all.front().first.cfg.vm;
  std::vector<std::string> header = {"algoritmo",  "espera", "turnaround", "resposta", "throughput",
                                     "ociosa(%)", "trocas", "preempções", "deadlines perdidos", "tempo total"};
  if (vm) {
    header.push_back("page_faults");
  }

  std::vector<std::vector<std::string>> rows;
  for (const auto &[r, m] : all) {
    const global_metrics &g = m.global;
    std::vector<std::string> row = {algorithm_name(r.algorithm),
                                    fmt(g.avg_waiting, 2),
                                    fmt(g.avg_turnaround, 2),
                                    fmt(g.avg_response, 2),
                                    fmt(g.throughput, 3),
                                    fmt(g.idle_pct, 1),
                                    std::to_string(g.context_switches),
                                    std::to_string(g.preemptions),
                                    std::to_string(g.deadline_misses) + "/" + std::to_string(g.n),
                                    std::to_string(g.makespan)};
    if (vm) {
      row.push_back(std::to_string(g.page_faults));
    }
    rows.push_back(row);
  }

  out << "Comparativo (médias por processo)\n";
  print_grid(out, header, rows);
}

void write_csv(std::ostream &out, const simulation_result &r, const metrics_report &m) {
  out << "algoritmo,id,chegada,execucao,deadline,prioridade,inicios,termino,espera,turnaround,resposta,"
         "deadline_ok,page_faults,tempo_bloqueado\n";
  for (const process_metrics &p : m.processes) {
    out << algorithm_name(r.algorithm) << "," << p.id << "," << p.arrival << "," << p.burst << "," << p.deadline << ","
        << p.priority << "," << join(p.starts, ";") << "," << p.finish << "," << p.waiting << "," << p.turnaround << ","
        << p.response << "," << (p.deadline_ok ? "sim" : "nao") << "," << p.page_faults << "," << p.blocked_time
        << "\n";
  }
}

static const char *kind_name(slot_kind k) {
  switch (k) {
  case slot_kind::RUN:
    return "execucao";
  case slot_kind::OVERHEAD:
    return "sobrecarga";
  case slot_kind::IDLE:
    return "ociosa";
  case slot_kind::BLOCKED:
    return "disco";
  }
  return "?";
}

static nlohmann::ordered_json segment_json(const simulation_result &r, const segment &s) {
  nlohmann::ordered_json j;
  j["inicio"] = s.start;
  j["fim"] = s.end;
  j["tipo"] = kind_name(s.kind);
  j["processo"] = s.proc >= 0 ? nlohmann::ordered_json(r.procs[s.proc].spec.id) : nlohmann::ordered_json(nullptr);
  j["estouro"] = s.late;
  return j;
}

nlohmann::ordered_json to_json(const simulation_result &r, const metrics_report &m) {
  using oj = nlohmann::ordered_json;
  oj j;
  j["algoritmo"] = algorithm_name(r.algorithm);

  oj cfg;
  cfg["quantum"] = r.cfg.quantum;
  cfg["sobrecarga_contexto"] = r.cfg.context_overhead;
  cfg["sobrecarga_modo"] = r.cfg.overhead == overhead_mode::ON_SWITCH ? "troca" : "preempcao";
  cfg["custo_disco"] = r.cfg.disk_cost;
  cfg["seed"] = r.cfg.seed;
  cfg["memoria_virtual"] = r.cfg.vm;
  cfg["molduras"] = r.cfg.frames;
  cfg["substituicao"] = r.cfg.replacement == replacement_policy::LRU ? "LRU" : "FIFO";
  cfg["fatia_cfs"] = r.cfg.cfs_granularity;
  j["configuracao"] = cfg;

  oj gantt = oj::array();
  for (const segment &s : r.gantt) {
    gantt.push_back(segment_json(r, s));
  }
  j["gantt"] = gantt;

  oj blocked = oj::array();
  for (const segment &s : r.blocked) {
    blocked.push_back(segment_json(r, s));
  }
  j["bloqueios"] = blocked;

  oj procs = oj::array();
  for (const process_metrics &p : m.processes) {
    oj x;
    x["id"] = p.id;
    x["chegada"] = p.arrival;
    x["execucao"] = p.burst;
    x["deadline"] = p.deadline;
    x["prioridade"] = p.priority;
    x["inicios"] = p.starts;
    x["termino"] = p.finish;
    x["espera"] = p.waiting;
    x["turnaround"] = p.turnaround;
    x["resposta"] = p.response;
    x["deadline_ok"] = p.deadline_ok;
    x["page_faults"] = p.page_faults;
    x["tempo_bloqueado"] = p.blocked_time;
    procs.push_back(x);
  }
  j["processos"] = procs;

  const global_metrics &g = m.global;
  oj resumo;
  resumo["tempo_total"] = g.makespan;
  resumo["espera_media"] = g.avg_waiting;
  resumo["turnaround_medio"] = g.avg_turnaround;
  resumo["resposta_media"] = g.avg_response;
  resumo["throughput"] = g.throughput;
  resumo["ociosa_pct"] = g.idle_pct;
  resumo["ociosa_sem_processo_pct"] = g.pure_idle_pct;
  resumo["sobrecarga_pct"] = g.overhead_pct;
  resumo["trocas_de_contexto"] = g.context_switches;
  resumo["preempcoes"] = g.preemptions;
  resumo["deadlines_perdidos"] = g.deadline_misses;
  resumo["page_faults"] = g.page_faults;
  j["resumo"] = resumo;

  oj events = oj::array();
  for (const sim_event &e : r.events) {
    oj x;
    x["t"] = e.t;
    x["tipo"] = event_name(e.type);
    x["processo"] = e.proc >= 0 ? oj(r.procs[e.proc].spec.id) : oj(nullptr);
    x["detalhe"] = e.detail;
    oj ready = oj::array();
    for (int i : e.ready) {
      ready.push_back(r.procs[i].spec.id);
    }
    x["fila"] = ready;
    events.push_back(x);
  }
  j["eventos"] = events;

  return j;
}

} // namespace report
