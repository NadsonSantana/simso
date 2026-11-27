#include <doctest/doctest.h>

#include <fstream>
#include <sstream>

#include "helpers.h"
#include "output/report.h"

static std::string error_of(const std::string &text) {
  try {
    make_payload(text);
  } catch (const payload_error &e) {
    return e.what();
  }
  return "";
}

TEST_CASE("Entrada: valores padrão") {
  payload p = make_payload(R"({"processos": [{"id": "A", "chegada": 0, "execucao": 1, "deadline": 1, "prioridade": 1}]})");
  CHECK(p.cfg.quantum == 2);
  CHECK(p.cfg.context_overhead == 1);
  CHECK(p.cfg.seed == 42);
  CHECK_FALSE(p.cfg.vm);
  CHECK(p.cfg.overhead == overhead_mode::ON_SWITCH);
}

TEST_CASE("Entrada: id numérico vira texto") {
  payload p = make_payload(R"({"processos": [{"id": 7, "chegada": 0, "execucao": 1, "deadline": 1, "prioridade": 1}]})");
  CHECK(p.processes[0].id == "7");
}

TEST_CASE("Entrada: mensagens apontam o campo com problema") {
  CHECK(error_of(R"({"processos": [{"id": "A", "chegada": 0, "deadline": 1, "prioridade": 1}]})") ==
        "processos[0].execucao: campo obrigatório ausente");
  CHECK(error_of(R"({"processos": [{"id": "A", "chegada": -1, "execucao": 1, "deadline": 1, "prioridade": 1}]})") ==
        "processos[0].chegada: deve ser >= 0 (recebido -1)");
  CHECK(error_of(R"({"processos": [{"id": "A", "chegada": 0, "execucao": 1.5, "deadline": 1, "prioridade": 1}]})") ==
        "processos[0].execucao: deve ser um número inteiro");
  CHECK(error_of(R"({"processos": [
          {"id": "A", "chegada": 0, "execucao": 1, "deadline": 1, "prioridade": 1},
          {"id": "A", "chegada": 0, "execucao": 1, "deadline": 1, "prioridade": 1}]})") ==
        "processos[1].id: \"A\" repetido");
  CHECK(error_of(R"({"processos": []})") == "processos: deve ser uma lista com pelo menos um processo");
  CHECK(error_of(R"({"quantum": 0, "processos": [{"id": "A", "chegada": 0, "execucao": 1, "deadline": 1, "prioridade": 1}]})") ==
        "quantum: deve ser >= 1 (recebido 0)");
}

TEST_CASE("Entrada: casos/ do projeto são válidos") {
  for (const char *name : {"caso_base", "caso_ociosidade", "caso_vm", "caso_deadlines"}) {
    CAPTURE(name);
    payload p = payload_from_file(std::string(SIMSO_CASOS_DIR) + "/" + name + ".json");
    CHECK_NOTHROW(finalize_payload(p));
  }
}

TEST_CASE("Saídas: SVG tem as cores e a linha de deadline") {
  simulation_result r = simulate(make_payload(CASO_BASE), SJF);
  metrics_report m = compute_metrics(r);
  std::string svg = gantt::to_svg(r, m);
  CHECK(svg.find("#047554") != std::string::npos);           // verde: execução
  CHECK(svg.find("hce4714e29172") != std::string::npos);     // vermelho listrado: sobrecarga
  CHECK(svg.find("#6b7480") != std::string::npos);           // cinza: estouro (P2)
  CHECK(svg.find("stroke-dasharray") != std::string::npos);  // deadline
}

TEST_CASE("Saídas: JSON e CSV") {
  simulation_result r = simulate(make_payload(CASO_BASE), FIFO);
  metrics_report m = compute_metrics(r);
  auto j = report::to_json(r, m);
  CHECK(j["algoritmo"] == "FIFO");
  CHECK(j["processos"][1]["espera"] == 5);
  CHECK(j["resumo"]["trocas_de_contexto"] == 2);

  std::ostringstream csv;
  report::write_csv(csv, r, m);
  CHECK(csv.str().find("FIFO,P2,1,4,12,1,6,10,5,9,5,sim,0,0") != std::string::npos);
}
