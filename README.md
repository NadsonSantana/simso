# SimSO — Simulador de Escalonamento de Processos

Trabalho de Sistemas Operacionais. O simulador executa 7 algoritmos de
escalonamento numa CPU single-core, desenha o Gantt e calcula as métricas
pedidas no enunciado. A estrutura segue o `trabalho-so-2026.1`: C++20, CMake,
um par `.h/.cc` por algoritmo e um documento por algoritmo em `back-end/docs/`.

| Algoritmo | `--alg` | Tipo |
|-----------|---------|------|
| FIFO / FCFS | `fifo` | não preemptivo |
| SJF | `sjf` | não preemptivo |
| Round-Robin | `rr` | preemptivo, quantum fixo |
| Prioridades | `prio` | preemptivo, 1 = maior |
| EDF | `edf` | preemptivo |
| CFS-Sim | `cfs` | preemptivo, justo (vruntime) |
| Autoral: Fuzzy | `fuzzy` | preemptivo, lógica fuzzy |

---

## 🚀 Como compilar

Requisitos: CMake ≥ 3.20, um compilador C++20 (GCC 10+, Clang 12+ ou MSVC 2019+)
e acesso ao GitHub na primeira compilação (as bibliotecas são baixadas pelo
`FetchContent`: nlohmann/json, CLI11, doctest e stb).

```bash
cd back-end
make          # compila (build/linux/simso)
make test     # roda os testes automáticos
make casos    # roda casos/*.json com os 7 algoritmos e grava tudo em out/
make clean
```

---

## 💻 Como usar

```bash
./back-end/build/linux/simso --alg cfs --input casos/caso_base.json \
    --gantt out/caso1.png --log out/caso1.log --seed 42 --delay 150
```

| Opção | Descrição |
|-------|-----------|
| `--alg` | `fifo`, `sjf`, `rr`, `prio`, `edf`, `cfs`, `fuzzy` ou `all` (padrão) |
| `--input` | arquivo JSON de entrada (obrigatório) |
| `--gantt` | grava o Gantt em `.png` ou `.svg` |
| `--log` | grava o log de eventos (chegadas, despachos, preempções, page faults...) |
| `--json`, `--csv` | grava o resultado completo / a tabela final |
| `--delay` | modo passo a passo: mostra cada evento no terminal com pausa em ms |
| `--seed` | sobrescreve o seed (sorteio das páginas da memória virtual) |
| `--quantum`, `--sobrecarga`, `--custo-disco` | sobrescrevem os valores do JSON |
| `--modo-sobrecarga` | `troca` (padrão: toda troca custa) ou `preempcao` |
| `--vm`, `--no-vm`, `--molduras`, `--substituicao` | memória virtual |
| `--fatia-cfs` | Δt entre reavaliações do CFS-Sim |
| `--verbose` | mostra o log de eventos sem pausa |

Com `--alg all`, cada arquivo ganha o sufixo do algoritmo
(`out/caso1.png` → `out/caso1_fifo.png`, ...) e o terminal mostra uma tabela
comparativa no final.

### Saídas

- **Gantt:** verde = execução, vermelho = sobrecarga de contexto,
  cinza = execução depois do deadline, linha tracejada = deadline absoluto,
  triângulo = chegada. Com memória virtual: âmbar hachurado = espera pelo
  disco, triângulo âmbar = page fault.
- **Tabela final:** chegada, execucao, deadline, prioridade, inicio(s),
  termino, espera, turnaround, resposta, deadline_ok?
- **Resumo:** médias, throughput, % de CPU ociosa (ociosa + sobrecarga),
  trocas de contexto, preempções, deadlines perdidos, page faults.

---

## 📥 Formato de entrada

```json
{
  "quantum": 2,
  "sobrecarga_contexto": 1,
  "custo_disco": 3,
  "seed": 42,
  "processos": [
    {"id": "P1", "chegada": 0, "execucao": 5, "deadline": 8,  "prioridade": 2, "num_paginas": 6},
    {"id": "P2", "chegada": 1, "execucao": 4, "deadline": 12, "prioridade": 1, "num_paginas": 4},
    {"id": "P3", "chegada": 3, "execucao": 6, "deadline": 14, "prioridade": 3, "num_paginas": 3}
  ]
}
```

| Campo | Padrão | Descrição |
|-------|--------|-----------|
| `quantum` | 2 | quantum do Round-Robin |
| `sobrecarga_contexto` | 1 | custo de cada troca de contexto (conta como CPU ociosa) |
| `sobrecarga_modo` | `"troca"` | `"troca"` ou `"preempcao"` |
| `custo_disco` | 0 | espera de um page fault |
| `seed` | 42 | sorteio das páginas acessadas |
| `memoria_virtual` | automático | ligada se `custo_disco > 0` e algum processo tem `num_paginas` |
| `molduras` | metade das páginas | molduras de memória física |
| `substituicao` | `"LRU"` | `"LRU"` ou `"FIFO"` |
| `fatia_cfs` | 1 | Δt do CFS-Sim |
| `algoritmo` | — | usado quando `--alg` não é informado |

Por processo, `id`, `chegada`, `execucao`, `deadline` e `prioridade` são
obrigatórios; `num_paginas` é opcional. Erros apontam o campo, por exemplo
`processos[0].execucao: campo obrigatório ausente`.

---

## 📂 Estrutura

```
casos/                 # casos do enunciado: base, ociosidade, memória virtual, deadlines
scripts/               # comparar_todos.sh (usado por make casos)
back-end/
  cli.cc               # programa simso
  internals/           # motor, entrada, métricas, memória virtual, gerador aleatório
  schedulers/          # uma política por arquivo (policy.h = interface comum)
  output/              # Gantt (SVG/PNG), tabelas, CSV/JSON, log de eventos
  docs/                # engine.md e um documento por algoritmo
  tests/               # testes automáticos (doctest)
```

Leia primeiro [back-end/docs/engine.md](back-end/docs/engine.md): ele explica
o motor comum e as regras de troca de contexto.

A interface web (React) do `trabalho-so-2026.1` ainda não foi portada.
