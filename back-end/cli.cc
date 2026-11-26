#include <CLI/CLI.hpp>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "internals/engine.h"
#include "internals/metrics.h"
#include "internals/payload.h"
#include "output/event_logger.h"
#include "output/gantt.h"
#include "output/report.h"

namespace fs = std::filesystem;

static std::string lowercase(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
  return s;
}

// com vários algoritmos, cada saída ganha o sufixo do algoritmo: out/caso1.png -> out/caso1_fifo.png
static std::string output_path(const std::string &base, algorithms alg, bool multiple) {
  if (base.empty() || !multiple) {
    return base;
  }
  fs::path p(base);
  std::string name = p.stem().string() + "_" + lowercase(algorithm_name(alg)) + p.extension().string();
  return (p.parent_path() / name).string();
}

static void ensure_parent(const std::string &path) {
  fs::path p(path);
  if (p.has_parent_path()) {
    fs::create_directories(p.parent_path());
  }
}

static std::ofstream open_output(const std::string &path) {
  ensure_parent(path);
  std::ofstream out(path);
  if (!out) {
    throw std::runtime_error("não foi possível gravar \"" + path + "\"");
  }
  return out;
}

int main(int argc, char **argv) {
  CLI::App app{"simso - simulador de escalonamento de processos"};
  app.set_version_flag("--version", "simso 1.0");

  std::string alg_name, input, gantt_path, log_path, json_path, csv_path, replacement, mode;
  uint64_t seed = 0;
  int delay = 0, quantum = 0, overhead = 0, disk = 0, frames = 0, granularity = 0;
  bool verbose = false;

  app.add_option("--alg,-a", alg_name, "algoritmo: fifo, sjf, rr, prio, edf, cfs, fuzzy ou all (padrão: o da entrada, ou all)");
  app.add_option("--input,-i", input, "arquivo JSON com os processos")->required()->check(CLI::ExistingFile);
  app.add_option("--gantt,-g", gantt_path, "grava o Gantt (.png ou .svg)");
  app.add_option("--log,-l", log_path, "grava o log de eventos");
  app.add_option("--json", json_path, "grava o resultado completo em JSON");
  app.add_option("--csv", csv_path, "grava a tabela final em CSV");
  auto *seed_opt = app.add_option("--seed,-s", seed, "sobrescreve o seed da entrada");
  app.add_option("--delay,-d", delay, "modo passo a passo: pausa em ms entre eventos")->check(CLI::NonNegativeNumber);
  auto *quantum_opt = app.add_option("--quantum,-q", quantum, "sobrescreve o quantum")->check(CLI::PositiveNumber);
  auto *overhead_opt =
      app.add_option("--sobrecarga", overhead, "sobrescreve sobrecarga_contexto")->check(CLI::NonNegativeNumber);
  auto *mode_opt = app.add_option("--modo-sobrecarga", mode, "quando cobrar a sobrecarga: troca ou preempcao")
                       ->transform(CLI::IsMember({"troca", "preempcao"}, CLI::ignore_case));
  auto *disk_opt = app.add_option("--custo-disco", disk, "sobrescreve custo_disco")->check(CLI::NonNegativeNumber);
  auto *frames_opt = app.add_option("--molduras", frames, "molduras de memória física")->check(CLI::PositiveNumber);
  auto *repl_opt = app.add_option("--substituicao", replacement, "substituição de páginas: lru ou fifo")
                       ->transform(CLI::IsMember({"lru", "fifo"}, CLI::ignore_case));
  auto *gran_opt = app.add_option("--fatia-cfs", granularity, "Δt do CFS-Sim")->check(CLI::PositiveNumber);
  auto *vm_flag = app.add_flag("--vm", "liga a memória virtual");
  auto *no_vm_flag = app.add_flag("--no-vm", "desliga a memória virtual")->excludes(vm_flag);
  app.add_flag("--verbose,-v", verbose, "mostra o log de eventos no terminal");

  CLI11_PARSE(app, argc, argv);

  try {
    payload p = payload_from_file(input);

    // as opções da linha de comando têm precedência sobre o JSON
    if (*seed_opt) {
      p.cfg.seed = seed;
    }
    if (*quantum_opt) {
      p.cfg.quantum = quantum;
    }
    if (*overhead_opt) {
      p.cfg.context_overhead = overhead;
    }
    if (*mode_opt) {
      p.cfg.overhead = lowercase(mode) == "troca" ? overhead_mode::ON_SWITCH : overhead_mode::ON_PREEMPT;
    }
    if (*disk_opt) {
      p.cfg.disk_cost = disk;
    }
    if (*frames_opt) {
      p.cfg.frames = frames;
    }
    if (*repl_opt) {
      p.cfg.replacement = lowercase(replacement) == "lru" ? replacement_policy::LRU : replacement_policy::FIFO;
    }
    if (*gran_opt) {
      p.cfg.cfs_granularity = granularity;
    }
    if (vm_flag->count()) {
      p.cfg.vm = true;
    }
    if (no_vm_flag->count()) {
      p.cfg.vm = false;
    }
    finalize_payload(p);

    std::vector<algorithms> algs;
    if (alg_name.empty() && p.has_algorithm) {
      algs = {p.algorithm};
    } else if (alg_name.empty() || lowercase(alg_name) == "all") {
      algs.assign(ALL_ALGORITHMS.begin(), ALL_ALGORITHMS.end());
    } else {
      algorithms a;
      if (!algorithm_from_string(alg_name, &a)) {
        std::cerr << "erro: algoritmo desconhecido \"" << alg_name << "\" (use fifo, sjf, rr, prio, edf, cfs, fuzzy ou all)\n";
        return 2;
      }
      algs = {a};
    }
    bool multiple = algs.size() > 1;

    std::cout << "Entrada: " << input << "  (" << p.processes.size() << " processos, quantum=" << p.cfg.quantum
              << ", sobrecarga=" << p.cfg.context_overhead << ", memória virtual "
              << (p.cfg.vm ? "ligada" : "desligada") << ")\n";

    report::runs all;
    for (algorithms a : algs) {
      std::string lp = output_path(log_path, a, multiple);
      std::ofstream log_file;
      if (!lp.empty()) {
        log_file = open_output(lp);
      }

      std::cout << "\n== " << algorithm_name(a) << " ==\n";
      event_logger logger(lp.empty() ? nullptr : &log_file, (verbose || delay > 0) ? &std::cout : nullptr, delay);

      Simulator sim(p, a);
      simulation_result r = sim.run(&logger);
      metrics_report m = compute_metrics(r);

      if (verbose || delay > 0) {
        std::cout << "\n";
      }
      std::cout << "Gantt (CPU): " << gantt::to_text(r) << "\n\n";
      report::print_table(std::cout, r, m);
      std::cout << "\n";
      report::print_summary(std::cout, r, m);

      if (!gantt_path.empty()) {
        std::string gp = output_path(gantt_path, a, multiple);
        ensure_parent(gp);
        gantt::write(r, m, gp);
        std::cout << "  Gantt gravado em " << gp << "\n";
      }
      if (!json_path.empty()) {
        std::string jp = output_path(json_path, a, multiple);
        open_output(jp) << report::to_json(r, m).dump(2) << "\n";
      }
      if (!csv_path.empty()) {
        std::string cp = output_path(csv_path, a, multiple);
        std::ofstream out = open_output(cp);
        report::write_csv(out, r, m);
      }
      if (!lp.empty()) {
        std::cout << "  log gravado em " << lp << "\n";
      }

      all.emplace_back(std::move(r), std::move(m));
    }

    if (multiple) {
      std::cout << "\n";
      report::print_comparison(std::cout, all);
    }
  } catch (const payload_error &e) {
    std::cerr << "erro na entrada: " << e.what() << "\n";
    return 1;
  } catch (const std::exception &e) {
    std::cerr << "erro: " << e.what() << "\n";
    return 1;
  }
  return 0;
}
