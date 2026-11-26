#include "fuzzy.h"

#include <algorithm>

// funções de pertinência
static double ramp_down(double x, double a, double b) {
  if (x <= a) {
    return 1.0;
  }
  if (x >= b) {
    return 0.0;
  }
  return (b - x) / (b - a);
}

static double ramp_up(double x, double a, double b) { return 1.0 - ramp_down(x, a, b); }

static double triangle(double x, double a, double b, double c) {
  if (x <= a || x >= c) {
    return 0.0;
  }
  return x <= b ? (x - a) / (b - a) : (c - x) / (c - b);
}

FuzzyScheduler::FuzzyScheduler(const sim_config &cfg, const std::vector<process> &processes) {
  double total = 0;
  int longest = 1;
  min_priority = max_priority = processes.empty() ? 1 : processes[0].priority;
  for (const process &p : processes) {
    total += p.burst;
    longest = std::max(longest, p.burst);
    min_priority = std::min(min_priority, p.priority);
    max_priority = std::max(max_priority, p.priority);
  }
  scale = std::max(1.0, processes.empty() ? 1.0 : total / processes.size());
  max_burst = longest;

  // trocar de processo custa sobrecarga: quanto maior ela, maior a vantagem exigida
  margin = std::min(0.25, 0.05 * (1 + cfg.context_overhead));
}

double FuzzyScheduler::urgency(const process_runtime &p, int now, bool waiting) const {
  // 1. entradas
  double slack = p.spec.deadline - now - p.remaining; // folga até o deadline (u.t.)
  double s = slack / scale;
  bool lost = slack < 0; // o deadline já não pode ser cumprido

  double r = p.remaining / max_burst;

  double pr = max_priority > min_priority
                  ? static_cast<double>(p.spec.priority - min_priority) / (max_priority - min_priority)
                  : 0.5; // todos iguais: prioridade neutra

  double w = waiting ? (now - p.ready_since) / scale : 0.0;

  // 2. fuzzificação
  double critica = lost ? 0.0 : ramp_down(s, 0, 1);
  double proxima = lost ? 0.0 : triangle(s, 0, 1.5, 3);
  double folgada = ramp_up(s, 2, 4);

  double curto = ramp_down(r, 0.2, 0.5);
  double medio = triangle(r, 0.2, 0.5, 0.8);
  double longo = ramp_up(r, 0.5, 0.8);

  double alta = ramp_down(pr, 0, 0.5);
  double media = triangle(pr, 0, 0.5, 1);
  double baixa = ramp_up(pr, 0.5, 1);

  double espera_longa = ramp_up(w, 1, 3);

  // 3. regras: força (E = mínimo) e urgência de saída
  struct rule {
    double strength;
    double output;
  };
  const rule rules[] = {
      {critica, 1.00},                     // folga crítica              -> urgentíssimo
      {std::min(proxima, curto), 0.85},    // folga próxima e curto      -> muito urgente
      {proxima, 0.70},                     // folga próxima              -> urgente
      {std::min(alta, curto), 0.75},       // prioridade alta e curto    -> urgente
      {alta, 0.60},                        // prioridade alta            -> relevante
      {espera_longa, 0.65},                // esperando há muito tempo   -> envelhecimento
      {curto, 0.55},                       // falta pouco                -> relevante
      {media, 0.45},                       // prioridade média           -> neutro
      {medio, 0.40},                       // restante médio             -> neutro
      {folgada, 0.25},                     // deadline folgado           -> pode esperar
      {std::min(folgada, baixa), 0.20},    // folgado e prioridade baixa -> pode esperar
      {std::min(longo, baixa), 0.15},      // longo e prioridade baixa   -> pode esperar
      {lost ? 1.0 : 0.0, 0.30},            // deadline perdido           -> cede aos viáveis
  };

  // 4. defuzzificação: média ponderada das saídas
  double num = 0, den = 0;
  for (const rule &x : rules) {
    num += x.strength * x.output;
    den += x.strength;
  }
  return den > 0 ? num / den : 0.5;
}

bool FuzzyScheduler::before(const process_runtime &a, const process_runtime &b, int now) const {
  double ua = urgency(a, now, true);
  double ub = urgency(b, now, true);
  if (ua != ub) {
    return ua > ub;
  }
  return arrival_order(a, b);
}

bool FuzzyScheduler::should_preempt(process_runtime &running, int now) {
  process_runtime *best = peek(now);
  if (!best) {
    return false;
  }
  // histerese: só troca se a vantagem compensar a sobrecarga
  return urgency(*best, now, true) > urgency(running, now, false) + margin;
}
