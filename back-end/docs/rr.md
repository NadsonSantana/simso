# Round-Robin

Implementado em `schedulers/rr.h` / `schedulers/rr.cc` (`algorithms::RR`).

## Regra

- **Preemptivo**, fila circular com `quantum` fixo.
- Chegadas, preemptados e processos que voltam do disco entram no **fim** da fila.
- O motor admite as chegadas de `t` antes de decidir a preempção em `t`:
  quem chega no mesmo instante em que o quantum acaba fica **na frente** de
  quem perdeu a CPU.
- Se o quantum acaba e a fila está vazia, o processo ganha um novo quantum
  **sem troca de contexto** (o repositório de referência cobrava sobrecarga
  nesse caso).

## Caso base (quantum=2)

```
P1[0,2) S[2,3) P2[3,5) S[5,6) P1[6,8) S[8,9) P3[9,11) S[11,12) P2![12,14) S[14,15) P1![15,16)
```

- t=2: quantum de P1 acaba; fila [P2, P1]; P3 chega em 3, durante a sobrecarga.
- t=5: fila [P1, P3, P2]. t=8: fila [P3, P2, P1].
- P3 termina em 11; P2 e P1 terminam depois dos seus deadlines.

3 preempções, 5 trocas. Melhor tempo de resposta (2.67), mas a sobrecarga
ocupa 31% da CPU.
