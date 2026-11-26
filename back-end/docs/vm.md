# Memória virtual (bônus)

Implementado em `internals/memory.h` / `internals/memory.cc` e no passo 3 do
motor (`internals/engine.cc`).

## Modelo

| Ponto | Escolha |
|-------|---------|
| Molduras | conjunto **global**, compartilhado. `molduras` no JSON; se ausente, metade da soma de `num_paginas`, arredondada para cima |
| Carga | por demanda: o primeiro acesso a cada página sempre falta |
| Substituição | LRU (padrão) ou FIFO (`substituicao`) |
| Fim do processo | libera as molduras dele |
| Disco | sem fila: cada falta espera `custo_disco` |
| Ligada quando | `memoria_virtual: true`, ou por padrão se `custo_disco > 0` e algum processo tem `num_paginas` |

## Acessos e o seed

Cada unidade de execução acessa uma página. A sequência de cada processo é
**gerada antes da simulação** a partir do `seed` e da posição do processo:
todos os algoritmos veem exatamente os mesmos acessos, e a comparação é justa.
Em 80% dos acessos o processo fica na mesma página ou numa vizinha
(localidade); nos outros 20%, salta para uma qualquer.

O gerador é o splitmix64 (`internals/rng.h`), e não
`std::uniform_int_distribution`, que dá resultados diferentes em GCC, Clang e
MSVC.

## Page fault

1. A unidade em que a falta ocorre não conta como execução.
2. O processo bloqueia até `t + custo_disco`. A moldura é reservada na hora e
   fica **fixada** até o dono executar com ela, para não ser roubada enquanto
   ele espera (por isso `molduras` precisa ser ≥ processos com páginas).
3. A CPU fica livre: o algoritmo escolhe outro processo (com sobrecarga, se
   houver troca) ou a CPU fica ociosa.
4. Quando a página chega, o processo volta para a fila de prontos.

No FIFO e no SJF, um page fault **não é preempção**: o processo sai porque
bloqueou, não porque o algoritmo o interrompeu.

## Métricas

- A espera inclui o tempo bloqueado (espera = turnaround − execução).
- A tabela ganha as colunas `page_faults` e `bloqueado`.
- No Gantt, a espera pelo disco aparece hachurada em âmbar e o page fault com
  um triângulo.

## Impacto (caso_vm.json, seed 42)

| Algoritmo | tempo total sem VM | com VM | page faults |
|-----------|-------------------|--------|-------------|
| FIFO | 17 | 28 | 8 |
| RR | 21 | 31 | 9 |
| EDF | 17 | 30 | 8 |
| CFS | 26 | 34 | 8 |

Gere de novo com `make casos` (arquivos `out/caso_vm.txt` e
`out/caso_vm_sem_vm.txt`).
