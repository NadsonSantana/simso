#include <httplib.h>
#include <nlohmann/json.hpp>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "internals/engine.h"
#include "internals/metrics.h"
#include "internals/payload.h"
#include "output/report.h"

using json = nlohmann::json;
using ordered_json = nlohmann::ordered_json;

static void add_cors_headers(httplib::Response &res) {
  res.set_header("Access-Control-Allow-Origin", "*");
  res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  res.set_header("Access-Control-Allow-Headers", "Accept, Content-Type");
  res.set_header("Access-Control-Max-Age", "86400");
}

static void send_error(httplib::Response &res, int status, const std::string &message) {
  ordered_json j;
  j["erro"] = message;
  res.status = status;
  res.set_content(j.dump(), "application/json");
}

// POST /simulate
//
// corpo: o mesmo JSON dos arquivos de casos/, mais "algoritmo"
//        ("fifo", "sjf", "rr", "prio", "edf", "cfs", "fuzzy" ou "all")
// resposta: {"resultados": [ ...um objeto por algoritmo, como em simso --json... ]}
static void simulate(const httplib::Request &req, httplib::Response &res) {
  add_cors_headers(res);

  json in;
  try {
    in = json::parse(req.body);
  } catch (const json::parse_error &e) {
    send_error(res, 400, std::string("JSON inválido: ") + e.what());
    return;
  }

  try {
    // "all" não é um algoritmo da entrada: tratamos aqui antes de validar
    bool all = false;
    if (in.is_object() && in.contains("algoritmo") && in["algoritmo"].is_string()) {
      std::string a = in["algoritmo"].get<std::string>();
      if (a == "all" || a == "ALL" || a == "todos") {
        all = true;
        in.erase("algoritmo");
      }
    }

    payload p = payload_from_json(in);
    finalize_payload(p);

    std::vector<algorithms> algs;
    if (all || !p.has_algorithm) {
      algs.assign(ALL_ALGORITHMS.begin(), ALL_ALGORITHMS.end());
    } else {
      algs = {p.algorithm};
    }

    ordered_json out;
    out["resultados"] = ordered_json::array();
    for (algorithms a : algs) {
      Simulator sim(p, a);
      simulation_result r = sim.run();
      metrics_report m = compute_metrics(r);
      out["resultados"].push_back(report::to_json(r, m));
    }

    res.status = 200;
    res.set_content(out.dump(), "application/json");
  } catch (const payload_error &e) {
    send_error(res, 400, e.what());
  } catch (const std::exception &e) {
    send_error(res, 500, e.what());
  }
}

int main(int argc, char **argv) {
  // uso: server [host] [porta]   (padrão: 127.0.0.1 8080)
  std::string host = argc > 1 ? argv[1] : "127.0.0.1";
  int port = argc > 2 ? std::atoi(argv[2]) : 8080;

  httplib::Server server;

  server.Options("/.*", [](const httplib::Request &, httplib::Response &res) {
    add_cors_headers(res);
    res.status = 204;
  });

  server.set_pre_routing_handler([](const httplib::Request &, httplib::Response &res) {
    res.user_data.set("start", std::chrono::steady_clock::now());
    return httplib::Server::HandlerResponse::Unhandled;
  });

  server.set_logger([](const httplib::Request &req, const httplib::Response &res) {
    auto *start = res.user_data.template get<std::chrono::steady_clock::time_point>("start");
    auto elapsed =
        start ? std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - *start).count()
              : 0;
    std::cout << req.method << " " << req.path << " " << res.status << " " << elapsed << "ms" << std::endl;
  });

  server.Get("/health", [](const httplib::Request &, httplib::Response &res) {
    add_cors_headers(res);
    res.set_content("{\"status\":\"ok\"}", "application/json");
  });

  server.Post("/simulate", simulate);

  std::cout << "simso server em http://" << host << ":" << port << std::endl;
  if (!server.listen(host, port)) {
    std::cerr << "erro: não foi possível escutar em " << host << ":" << port << std::endl;
    return 1;
  }
  return 0;
}
