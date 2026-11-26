# Autoral — Escalonador Fuzzy

Implementado em `schedulers/fuzzy.h` / `schedulers/fuzzy.cc` (`algorithms::FUZZY`).

## 1. Ideia

Um escalonador por **lógica fuzzy** (inferência de Sugeno de ordem zero). Em
vez de um único critério (chegada, tamanho, prioridade ou deadline), ele
combina quatro critérios numa **nota de urgência** entre 0 e 1 e executa o
processo de maior nota. É determinístico e cada decisão pode ser explicada
regra por regra, o que ajuda na arguição.

## 2. Entradas

| Variável | Cálculo | Conjuntos fuzzy |
|----------|---------|-----------------|
| folga | `(deadline − t − restante) / escala` | crítica, próxima, folgada (+ perdida se < 0) |
| restante | `restante / maior_execucao` | curto, médio, longo |
| prioridade | normalizada entre a menor e a maior da entrada | alta, média, baixa |
| espera | `(t − entrou_na_fila) / escala` | longa |

`escala` = execução média dos processos. Se todos têm a mesma prioridade, a
prioridade fica neutra (média) para não distorcer a nota.

## 3. Regras

| Se… | urgência |
|-----|----------|
| folga crítica | 1.00 |
| folga próxima **e** restante curto | 0.85 |
| prioridade alta **e** restante curto | 0.75 |
| folga próxima | 0.70 |
| espera longa (envelhecimento) | 0.65 |
| prioridade alta | 0.60 |
| restante curto | 0.55 |
| prioridade média | 0.45 |
| restante médio | 0.40 |
| deadline perdido | 0.30 |
| folga folgada | 0.25 |
| folgada **e** prioridade baixa | 0.20 |
| restante longo **e** prioridade baixa | 0.15 |

**E** = mínimo. Nota final = média das saídas ponderada pela força de cada regra.

## 4. Preempção com histerese

O processo na CPU só é interrompido se o melhor da fila tiver nota maior por
uma margem `0.05 × (1 + sobrecarga_contexto)` (no máximo 0.25). Assim, quanto
mais cara a troca, maior a vantagem exigida: o algoritmo **leva a sobrecarga
em conta**, coisa que o EDF não faz.

Processos com deadline já perdido descem para 0.30, cedendo a CPU aos que
ainda podem cumprir o seu.

## 5. Resultados (`scripts/comparar_todos.sh`)

| Caso | FIFO | EDF | Fuzzy |
|------|------|-----|-------|
| caso_deadlines: deadlines perdidos | 4/5 | 2/5 | **1/5** |
| caso_deadlines: resposta média | 9.60 | 3.60 | **3.00** |
| caso_base: deadlines perdidos | 0/3 | 0/3 | 1/3 |

No caso base o Fuzzy prefere atender P2 (prioridade 1) cedo e P1 estoura; o
EDF acerta tudo porque a carga é leve. O ganho do Fuzzy aparece quando há
conflito entre deadlines, prioridades e sobrecarga.
