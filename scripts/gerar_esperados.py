#!/usr/bin/env python3
"""Gera resultados/: o Gantt esperado e as métricas médias de cada algoritmo
em cada caso de casos/, saídos do próprio simulador.

Uso: python3 scripts/gerar_esperados.py [caminho/do/simso]
(ou `make esperados` na pasta back-end)
"""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SIMSO = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "back-end/build/linux/simso"
OUT = ROOT / "resultados"
ALGS = ["fifo", "sjf", "rr", "prio", "edf", "cfs", "fuzzy"]

CASOS = [
    ("caso_base", [], "Caso base do enunciado (sem memória virtual)"),
    ("caso_ociosidade", [], "Caso com ociosidade: processos chegam espaçados"),
    ("caso_deadlines", [], "Caso com deadlines apertados"),
    ("caso_vm", [], "Caso com memória virtual (bônus): num_paginas e custo_disco = 3"),
    ("caso_vm", ["--no-vm"], "O mesmo caso de memória virtual, com a memória virtual desligada"),
]


def num(v, d=2):
    return f"{v:.{d}f}".replace(".", ",")


def gantt_text(segs):
    parts = []
    for s in segs:
        if s["tipo"] == "sobrecarga":
            tag = "S"
        elif s["tipo"] == "ociosa":
            tag = "-"
        else:
            tag = s["processo"] + ("!" if s["estouro"] else "")
        parts.append(f"{tag}[{s['inicio']},{s['fim']})")
    return " ".join(parts)


def run(caso, extra, alg, tmp):
    js = Path(tmp) / f"{caso}_{alg}.json"
    subprocess.run([str(SIMSO), "--alg", alg, "--input", str(ROOT / "casos" / f"{caso}.json"), "--json", str(js), *extra],
                   check=True, stdout=subprocess.DEVNULL)
    data = json.loads(js.read_text(encoding="utf-8"))
    return data["resultados"][0] if "resultados" in data else data


def main():
    OUT.mkdir(exist_ok=True)
    md = [
        "# Resultados esperados",
        "",
        "Gantt e métricas de cada algoritmo em cada caso de `casos/`, gerados pelo próprio",
        "simulador com `python3 scripts/gerar_esperados.py` (ou `make esperados` em `back-end/`).",
        "Os Gantts do caso base foram conferidos à mão e estão fixados em `back-end/tests/test_policies.cc`.",
        "",
        "Notação do Gantt em texto: `P1[0,5)` = P1 executa de 0 a 5; `P1![8,9)` = execução depois do deadline;",
        "`S[5,6)` = sobrecarga de contexto; `-[2,5)` = CPU ociosa. Nas imagens: verde = execução,",
        "vermelho listrado = sobrecarga, cinza = estouro de deadline, linha tracejada = deadline absoluto.",
        "",
    ]
    with tempfile.TemporaryDirectory() as tmp:
        for caso, extra, titulo in CASOS:
            slug = caso + ("_sem_vm" if extra else "")
            (OUT / slug).mkdir(exist_ok=True)
            results = []
            for alg in ALGS:
                r = run(caso, extra, alg, tmp)
                subprocess.run([str(SIMSO), "--alg", alg, "--input", str(ROOT / "casos" / f"{caso}.json"),
                                "--gantt", str(OUT / slug / f"{alg}.svg"), *extra], check=True, stdout=subprocess.DEVNULL)
                results.append((alg, r))

            cfg = results[0][1]["configuracao"]
            procs = results[0][1]["processos"]
            vm = cfg["memoria_virtual"]
            md += [f"## {titulo}", "", f"Entrada: `casos/{caso}.json`" + (" com `--no-vm`" if extra else "") +
                   f" · quantum = {cfg['quantum']} · sobrecarga = {cfg['sobrecarga_contexto']}" +
                   (f" · custo_disco = {cfg['custo_disco']} · {cfg['molduras']} molduras {cfg['substituicao']}" if vm else ""), ""]
            md += ["| Processo | Chegada | Execução | Deadline | Prioridade |", "| --- | --- | --- | --- | --- |"]
            md += [f"| {p['id']} | {p['chegada']} | {p['execucao']} | {p['deadline']} | {p['prioridade']} |" for p in procs]
            md += ["", "**Métricas médias**", ""]
            head = "| Algoritmo | Espera | Turnaround | Resposta | Throughput | CPU ociosa | Trocas | Preempções | Deadlines perdidos | Tempo total |"
            sep = "| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |"
            if vm:
                head += " Page faults |"
                sep += " --- |"
            md += [head, sep]
            for alg, r in results:
                s = r["resumo"]
                row = (f"| {r['algoritmo']} | {num(s['espera_media'])} | {num(s['turnaround_medio'])} | {num(s['resposta_media'])} | "
                       f"{num(s['throughput'], 3)} | {num(s['ociosa_pct'], 1)}% | {s['trocas_de_contexto']} | {s['preempcoes']} | "
                       f"{s['deadlines_perdidos']} de {len(r['processos'])} | {s['tempo_total']} |")
                if vm:
                    row += f" {s['page_faults']} |"
                md.append(row)
            md += ["", "**Gantt esperado**", ""]
            for alg, r in results:
                md += [f"### {r['algoritmo']}", "", "```", gantt_text(r["gantt"]), "```", "",
                       f"![Gantt {r['algoritmo']} · {slug}]({slug}/{alg}.svg)", ""]
            print(f"ok: {slug}")
    (OUT / "README.md").write_text("\n".join(md), encoding="utf-8")
    print(f"ok: {OUT.relative_to(ROOT)}/README.md")


if __name__ == "__main__":
    main()
