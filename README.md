# SimSO — Simulador de Escalonamento de Processos

Trabalho de Sistemas Operacionais. O simulador executa 7 algoritmos de
escalonamento numa CPU single-core, desenha o Gantt e calcula as métricas
pedidas no enunciado. O back-end é C++20 com CMake, com um par `.h/.cc` por
algoritmo e um documento por algoritmo em `back-end/docs/`.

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
make esperados  # regenera resultados/: Gantt e métricas esperados de cada algoritmo
make run      # servidor da interface web em http://127.0.0.1:8080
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

O Gantt esperado e as métricas médias de cada algoritmo em cada caso de
`casos/` (inclusive o CFS-Sim) estão publicados em
[`resultados/`](resultados/README.md).

---

## 🌐 Interface web

Interface em React + Vite. Os componentes de formulário, cards, tabelas e
navegação vertical são os do **Salesforce Lightning Design System** (SLDS 1,
pacote `@salesforce-ux/design-system`, montados em
`front-end/src/components/slds.tsx`); por cima deles, a camada lúdica de
`front-end/src/styles/stage.css` dá a cara do sistema: fundo pontilhado, títulos
em Bricolage Grotesque, números em JetBrains Mono, texto em DM Sans e botões em
forma de ficha que afundam ao clicar.

| Página | O que faz |
|--------|-----------|
| Simulador | edita processos e parâmetros; no **palco**, os 7 algoritmos ficam em fichas, a CPU aparece como personagem (sorri executando, fica tonta na troca de contexto, cochila ociosa, franze a testa depois do deadline) ao lado do relógio e da fila de prontos, e o Gantt toca passo a passo com a espera tracejada, a chegada de cada processo e uma legenda do que acontece em cada instante; abaixo, o estado de cada processo, o log de eventos, os indicadores e a tabela final |
| Comparativo | roda os 7 algoritmos com a mesma entrada: linha do tempo da CPU de cada um, um placar de barras por métrica (o melhor valor em azul, com o selo "melhor") e tabela comparativa |
| Algoritmos | **Elenco e motor**: uma carta virável por algoritmo, com o Gantt do caso base, o lema, a regra e os números, e a roda do laço do motor (clique numa estação para ler o passo); na página do **Fuzzy**, um laboratório com controles de folga, restante, prioridade e espera que recalcula a urgência com as mesmas 13 regras de `schedulers/fuzzy.cc`; e a documentação de `back-end/docs/` |

Superfícies, raios e sombras seguem o
["Free Admin Dashboard"](https://www.figma.com/community/file/1391324549467752410/free-admin-dashboard)
de Ali, licenciado em CC BY 4.0; a cor de destaque é o azul do Lightning.
Todos os valores ficam em `front-end/src/styles/tokens.css` como tokens
semânticos (`--bg-canvas`, `--bg-surface`, `--text-primary`, `--accent-primary`,
`--chart-*`, `--status-*`...), com contraste WCAG AA conferido nos dois temas.
Os controles nativos (como a lista do campo "Entrada") seguem o tema por
`color-scheme`.

**Cores.** Neutros em ardósia fria (a mesma família nos dois temas) ocupam a
maior parte da tela; a primária azul do Lightning fica reservada a ação (botões,
foco, item ativo, cursor e o melhor valor nos gráficos); sobrecarga, erros e
espera usam tons quentes, opostos ao azul, para nunca parecerem ação. Os estados
do Gantt seguem o enunciado (verde = execução, vermelho = sobrecarga,
cinza = estouro) com tons escolhidos para daltonismo, e a sobrecarga e a espera
pelo disco têm listras, para não depender só da cor. Textos têm contraste
≥ 4,5:1 e bordas de campo, ícones e barras ≥ 3:1 nos dois temas. As rampas
(`--neutral-*`, `--primary-*`) e os tokens semânticos ficam em
`front-end/src/styles/tokens.css`; o Gantt em PNG/SVG da linha de comando usa
as mesmas cores do tema claro.

O tema (claro, escuro ou o do sistema) fica no alternador sol/lua/tela da
barra do topo, é lembrado entre visitas e começa seguindo o sistema operacional.
Cada processo tem uma cor de identidade, validada para daltonismo nos dois
temas (sempre ao lado do ID); o Gantt cresce em ordem de tempo e o cursor
desliza durante a reprodução; a CPU pulsa quando executa e balança na troca de
contexto; e o fim da reprodução sem nenhum deadline perdido ganha confete. Todas
as animações são desligadas quando o sistema pede movimento reduzido. Em telas
estreitas o palco empilha, e tabelas e Gantt rolam dentro do próprio card.

A simulação acontece no servidor C++ (`back-end/server.cc`, `POST /simulate`),
o mesmo motor da linha de comando. A fila de prontos mostrada em cada instante
vem dos eventos do motor, não é reconstruída no navegador.

```bash
# terminal 1: servidor em http://127.0.0.1:8080
cd back-end && make run

# terminal 2: interface em http://localhost:5173 (repassa /simulate para o servidor)
cd front-end && npm install && npm run dev
```

`npm run build` gera a versão de produção em `front-end/dist/`;
`npm run lint` roda o ESLint.

### API

`POST /simulate` recebe o mesmo JSON dos arquivos de `casos/` mais
`"algoritmo"` (`"fifo"`, ..., `"fuzzy"` ou `"all"`) e responde
`{"resultados": [...]}`, um objeto por algoritmo no mesmo formato de
`simso --json`. Entrada inválida responde 400 com `{"erro": "..."}` apontando o
campo.

### 🐳 Docker

```bash
docker compose up --build
```

A interface fica em http://localhost e a API atrás do nginx, no mesmo endereço.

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
resultados/            # Gantt (SVG e texto) e métricas médias esperados, por caso e algoritmo
relatorio/             # relatório em LaTeX (relatorio.tex, figuras/ e o PDF compilado)
scripts/               # comparar_todos.sh (make casos) e gerar_esperados.py (make esperados)
back-end/
  cli.cc               # programa simso
  server.cc            # servidor HTTP da interface web (POST /simulate)
  internals/           # motor, entrada, métricas, memória virtual, gerador aleatório
  schedulers/          # uma política por arquivo (policy.h = interface comum)
  output/              # Gantt (SVG/PNG), tabelas, CSV/JSON, log de eventos
  docs/                # engine.md e um documento por algoritmo
  tests/               # testes automáticos (doctest)
front-end/
  src/components/      # slds.tsx (componentes do Lightning), as telas,
                       # Cast.tsx (elenco e roda do motor), FuzzyLab.tsx
  src/lib/             # tipos, API, estado em cada instante, casos de exemplo
  src/styles/tokens.css  # tokens semânticos dos temas claro e escuro
  src/styles/app.css   # layout, acabamento do SLDS, Gantt e animações
  src/styles/stage.css # camada lúdica: palco, CPU personagem, fichas, placar, elenco
Dockerfile             # interface + servidor atrás do nginx
```

Leia primeiro [back-end/docs/engine.md](back-end/docs/engine.md): ele explica
o motor comum e as regras de troca de contexto.
