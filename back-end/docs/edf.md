# EDF — Earliest Deadline First

Implementado em `schedulers/edf.h` / `schedulers/edf.cc` (`algorithms::EDF`).

## Regra

- **Preemptivo**: executa o processo com o **deadline absoluto mais próximo**.
- Só interrompe por deadline estritamente mais próximo; empate por chegada.

## Caso base

```
P1[0,5) S[5,6) P2[6,10) S[10,11) P3[11,13)
```

P1 tem o deadline mais próximo (8) e ninguém o interrompe. Neste caso o EDF
coincide com o FIFO e cumpre todos os deadlines.

## Observação

O EDF é ótimo para uma CPU **sem sobrecarga**. Com sobrecarga de contexto
ele pode perder deadlines que outro escalonador cumpriria, porque não leva o
custo da troca em conta (veja `casos/caso_deadlines.json`: EDF perde 2, o
Fuzzy perde 1).
