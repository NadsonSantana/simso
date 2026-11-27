#ifndef GANTT_H
#define GANTT_H

#include <string>

#include "../internals/engine.h"
#include "../internals/metrics.h"
#include "canvas.h"

namespace gantt {

// linha da CPU em texto, ex.: "P1[0,5) S[5,6) P2[6,10) P2![10,12) -[12,14)"
//   Pn = execução, Pn! = execução depois do deadline, S = sobrecarga, - = ociosa
std::string to_text(const simulation_result &r);

// desenha o Gantt: verde = execução, vermelho listrado = sobrecarga,
// cinza = execução após o deadline, linha tracejada = deadline absoluto
void draw(const simulation_result &r, const metrics_report &m, Canvas &c);

std::string to_svg(const simulation_result &r, const metrics_report &m);
void write_png(const simulation_result &r, const metrics_report &m, const std::string &path);

// escolhe o formato pela extensão (.svg ou .png)
void write(const simulation_result &r, const metrics_report &m, const std::string &path);

} // namespace gantt

#endif
