#ifndef REPORT_H
#define REPORT_H

#include <nlohmann/json.hpp>

#include <ostream>
#include <utility>
#include <vector>

#include "../internals/engine.h"
#include "../internals/metrics.h"

namespace report {

typedef std::vector<std::pair<simulation_result, metrics_report>> runs;

// tabela final por processo, com a linha de médias
void print_table(std::ostream &out, const simulation_result &r, const metrics_report &m);

// resumo quantitativo do algoritmo
void print_summary(std::ostream &out, const simulation_result &r, const metrics_report &m);

// uma linha por algoritmo, para a análise comparativa
void print_comparison(std::ostream &out, const runs &all);

void write_csv(std::ostream &out, const simulation_result &r, const metrics_report &m);

nlohmann::ordered_json to_json(const simulation_result &r, const metrics_report &m);

} // namespace report

#endif
