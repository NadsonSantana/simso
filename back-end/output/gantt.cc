#include "gantt.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <stdexcept>

namespace gantt {

namespace {

// mesmas cores do tema claro da interface web (front-end/src/styles/tokens.css):
// neutros em ardósia fria, estados do Gantt validados para daltonismo
const color BG{255, 255, 255};
const color INK{24, 31, 39};       // --neutral-900
const color INK2{85, 95, 107};     // --neutral-600 (6,5:1 sobre branco)
const color GRID{226, 231, 236};   // --neutral-200
const color ROW{249, 250, 252};    // --neutral-50
const color RUN_C{4, 117, 84};     // verde: execução (#047554, 5,7:1)
const color LATE_C{107, 116, 128}; // cinza: estouro de deadline (#6b7480, 4,7:1)
const color OVH_C{209, 36, 47};    // vermelho: sobrecarga (#d1242f, 5,2:1)
const color OVH_STRIPE{240, 150, 156}; // listras da sobrecarga (codificação secundária)
const color IDLE_C{240, 243, 246}; // --neutral-100
const color IDLE_EDGE{140, 148, 159}; // --neutral-400 (3,1:1)
const color DISK_BG{251, 245, 223};
const color DISK_FG{172, 144, 8};  // mostarda: espera pelo disco (#ac9008)
const color FAULT_C{141, 84, 6};   // --amber-700
const color WHITE{255, 255, 255};

const double PAD = 20;
const double LABEL_W = 120;
const double TOP = 84;
const double ROW_H = 26;
const double ROW_GAP = 12;

struct geometry {
  int axis_end = 1;
  double unit = 30;
  double chart_x = PAD + LABEL_W;
  double width = 0, height = 0;
  double cpu_y = 0;
  double legend_y = 0;

  double x(double t) const { return chart_x + t * unit; }
  double row_y(int i) const { return TOP + i * (ROW_H + ROW_GAP); }
};

geometry layout(const simulation_result &r) {
  geometry g;
  int span = std::max(1, r.makespan);
  g.axis_end = span;
  // estende o eixo para mostrar deadlines próximos do fim (até 2x o tempo total)
  for (const process_runtime &p : r.procs) {
    if (p.spec.deadline > g.axis_end && p.spec.deadline <= 2 * span) {
      g.axis_end = p.spec.deadline;
    }
  }
  g.unit = std::clamp(960.0 / g.axis_end, 10.0, 40.0);
  g.width = std::max(760.0, g.chart_x + g.axis_end * g.unit + PAD + 40);
  g.cpu_y = TOP + r.procs.size() * (ROW_H + ROW_GAP) + 10;
  g.legend_y = g.cpu_y + ROW_H + 48;
  g.height = g.legend_y + 76;
  return g;
}

std::string fmt(double v, int precision) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.*f", precision, v);
  return buf;
}

std::string lowercase(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
  return s;
}

} // namespace

std::string to_text(const simulation_result &r) {
  std::string s;
  for (const segment &seg : r.gantt) {
    if (!s.empty()) {
      s += " ";
    }
    switch (seg.kind) {
    case slot_kind::RUN:
      s += r.procs[seg.proc].spec.id + (seg.late ? "!" : "");
      break;
    case slot_kind::OVERHEAD:
      s += "S";
      break;
    case slot_kind::IDLE:
      s += "-";
      break;
    case slot_kind::BLOCKED:
      s += "D";
      break;
    }
    s += "[" + std::to_string(seg.start) + "," + std::to_string(seg.end) + ")";
  }
  return s;
}

void draw(const simulation_result &r, const metrics_report &m, Canvas &c) {
  geometry g = layout(r);
  const sim_config &cfg = r.cfg;
  int n = static_cast<int>(r.procs.size());

  // título e configuração
  c.text(PAD, 24, std::string("SimSO · ") + algorithm_name(r.algorithm), INK, 18, text_anchor::START, true);
  std::string sub = "quantum=" + std::to_string(cfg.quantum) + "  sobrecarga=" + std::to_string(cfg.context_overhead) +
                    " (" + (cfg.overhead == overhead_mode::ON_SWITCH ? "toda troca" : "só preempção") + ")";
  if (r.algorithm == CFS) {
    sub += "  fatia_cfs=" + std::to_string(cfg.cfs_granularity);
  }
  sub += cfg.vm ? "  memória virtual: " + std::to_string(cfg.frames) + " molduras " +
                      (cfg.replacement == replacement_policy::LRU ? "LRU" : "FIFO") +
                      ", custo_disco=" + std::to_string(cfg.disk_cost) + ", seed=" + std::to_string(cfg.seed)
                : "  memória virtual: desligada";
  c.text(PAD, 48, sub, INK2, 11, text_anchor::START, false);

  // grade e eixo do tempo
  int step = g.unit >= 22 ? 1 : g.unit >= 12 ? 2 : 5;
  double grid_bottom = g.cpu_y + ROW_H;
  for (int k = 0; k <= g.axis_end; k++) {
    double x = g.x(k);
    c.line(x, TOP - 6, x, grid_bottom + 4, GRID, 1, false);
    if (k % step == 0 || k == g.axis_end) {
      c.text(x, grid_bottom + 16, std::to_string(k), INK2, 10, text_anchor::MIDDLE, false);
    }
  }
  c.text(g.x(g.axis_end), grid_bottom + 32, "tempo (u.t.)", INK2, 10, text_anchor::END, false);

  // uma linha por processo
  for (int i = 0; i < n; i++) {
    const process_runtime &p = r.procs[i];
    double y = g.row_y(i);
    c.rect(g.chart_x, y, g.axis_end * g.unit, ROW_H, ROW);
    c.text(PAD, y + ROW_H / 2, p.spec.id, INK, 13, text_anchor::START, true);
    c.text(g.chart_x - 10, y + ROW_H / 2,
           "p" + std::to_string(p.spec.priority) + " d" + std::to_string(p.spec.deadline), INK2, 10,
           text_anchor::END, false);

    // chegada: triângulo sob a linha
    c.triangle(g.x(p.spec.arrival), y + ROW_H + 1, 6, INK2, false);
  }

  // execução e sobrecarga em cada linha de processo
  for (const segment &s : r.gantt) {
    if (s.proc < 0) {
      continue;
    }
    double y = g.row_y(s.proc) + 3;
    if (s.kind == slot_kind::RUN) {
      c.rect(g.x(s.start), y, (s.end - s.start) * g.unit, ROW_H - 6, s.late ? LATE_C : RUN_C);
    } else if (s.kind == slot_kind::OVERHEAD) {
      c.hatch(g.x(s.start), y, (s.end - s.start) * g.unit, ROW_H - 6, OVH_C, OVH_STRIPE);
    }
  }

  // memória virtual: espera pelo disco e instante do page fault
  for (const segment &s : r.blocked) {
    c.hatch(g.x(s.start), g.row_y(s.proc) + 3, (s.end - s.start) * g.unit, ROW_H - 6, DISK_BG, DISK_FG);
  }
  for (const sim_event &e : r.events) {
    if (e.type == event_type::PAGE_FAULT) {
      c.triangle(g.x(e.t), g.row_y(e.proc) - 7, 6, FAULT_C, true);
    }
  }

  // deadline absoluto: linha vertical tracejada
  for (int i = 0; i < n; i++) {
    const process_runtime &p = r.procs[i];
    double y = g.row_y(i);
    if (p.spec.deadline <= g.axis_end) {
      double x = g.x(p.spec.deadline);
      c.line(x, y - 5, x, y + ROW_H + 5, INK, 2, true);
    } else {
      c.text(g.x(g.axis_end) + 6, y + ROW_H / 2, "d" + std::to_string(p.spec.deadline) + " >", INK2, 10,
             text_anchor::START, false);
    }
  }

  // linha da CPU
  double cy = g.cpu_y;
  c.text(PAD, cy + ROW_H / 2, "CPU", INK, 13, text_anchor::START, true);
  for (const segment &s : r.gantt) {
    double x = g.x(s.start), w = (s.end - s.start) * g.unit;
    if (s.kind == slot_kind::RUN) {
      c.rect(x, cy, w, ROW_H, s.late ? LATE_C : RUN_C);
      const std::string &id = r.procs[s.proc].spec.id;
      if (c.text_width(id, 11) + 4 <= w) {
        c.text(x + w / 2, cy + ROW_H / 2, id, WHITE, 11, text_anchor::MIDDLE, true);
      }
    } else if (s.kind == slot_kind::OVERHEAD) {
      c.hatch(x, cy, w, ROW_H, OVH_C, OVH_STRIPE);
    } else if (s.kind == slot_kind::IDLE) {
      c.rect(x, cy, w, ROW_H, IDLE_C);
      c.outline(x, cy, w, ROW_H, IDLE_EDGE);
    }
  }

  // legenda
  double lx = PAD, ly = g.legend_y;
  auto swatch = [&](color fill, const std::string &label) {
    c.rect(lx, ly - 5, 16, 10, fill);
    c.text(lx + 22, ly, label, INK2, 11, text_anchor::START, false);
    lx += 22 + c.text_width(label, 11) + 18;
  };
  swatch(RUN_C, "execução");
  swatch(LATE_C, "estouro de deadline");
  c.hatch(lx, ly - 5, 16, 10, OVH_C, OVH_STRIPE);
  c.text(lx + 22, ly, "sobrecarga de contexto", INK2, 11, text_anchor::START, false);
  lx += 22 + c.text_width("sobrecarga de contexto", 11) + 18;
  c.rect(lx, ly - 5, 16, 10, IDLE_C);
  c.outline(lx, ly - 5, 16, 10, IDLE_EDGE);
  c.text(lx + 22, ly, "CPU ociosa", INK2, 11, text_anchor::START, false);
  lx += 22 + c.text_width("CPU ociosa", 11) + 18;
  c.line(lx + 8, ly - 7, lx + 8, ly + 7, INK, 2, true);
  c.text(lx + 22, ly, "deadline", INK2, 11, text_anchor::START, false);
  lx += 22 + c.text_width("deadline", 11) + 18;
  c.triangle(lx + 8, ly - 4, 6, INK2, false);
  c.text(lx + 22, ly, "chegada", INK2, 11, text_anchor::START, false);
  lx += 22 + c.text_width("chegada", 11) + 18;
  if (cfg.vm) {
    // segunda linha da legenda para os itens da memória virtual
    lx = PAD;
    ly += 20;
    c.hatch(lx, ly - 5, 16, 10, DISK_BG, DISK_FG);
    c.text(lx + 22, ly, "aguardando disco", INK2, 11, text_anchor::START, false);
    lx += 22 + c.text_width("aguardando disco", 11) + 18;
    c.triangle(lx + 8, ly - 5, 6, FAULT_C, true);
    c.text(lx + 22, ly, "page fault", INK2, 11, text_anchor::START, false);
  }

  // resumo quantitativo
  const global_metrics &gm = m.global;
  std::string l1 = "espera média " + fmt(gm.avg_waiting, 2) + " · turnaround médio " + fmt(gm.avg_turnaround, 2) +
                   " · resposta média " + fmt(gm.avg_response, 2) + " · throughput " + fmt(gm.throughput, 3) +
                   " proc/u.t.";
  std::string l2 = "CPU ociosa " + fmt(gm.idle_pct, 1) + "% · trocas de contexto " +
                   std::to_string(gm.context_switches) + " · preempções " + std::to_string(gm.preemptions) +
                   " · deadlines perdidos " + std::to_string(gm.deadline_misses) + "/" + std::to_string(gm.n);
  if (cfg.vm) {
    l2 += " · page faults " + std::to_string(gm.page_faults);
  }
  double sy = g.height - 30;
  c.text(PAD, sy, l1, INK, 11, text_anchor::START, false);
  c.text(PAD, sy + 16, l2, INK, 11, text_anchor::START, false);
}

std::string to_svg(const simulation_result &r, const metrics_report &m) {
  geometry g = layout(r);
  SvgCanvas c(g.width, g.height, BG);
  draw(r, m, c);
  return c.str();
}

void write_png(const simulation_result &r, const metrics_report &m, const std::string &path) {
  geometry g = layout(r);
  RasterCanvas c(g.width, g.height, BG);
  draw(r, m, c);
  if (!c.write_png(path)) {
    throw std::runtime_error("não foi possível gravar \"" + path + "\"");
  }
}

void write(const simulation_result &r, const metrics_report &m, const std::string &path) {
  std::string ext = lowercase(path.size() >= 4 ? path.substr(path.size() - 4) : "");
  if (ext == ".svg") {
    std::ofstream out(path);
    if (!out) {
      throw std::runtime_error("não foi possível gravar \"" + path + "\"");
    }
    out << to_svg(r, m);
  } else if (ext == ".png") {
    write_png(r, m, path);
  } else {
    throw std::runtime_error("--gantt: use a extensão .png ou .svg (recebido \"" + path + "\")");
  }
}

} // namespace gantt
