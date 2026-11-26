# Prioridades (tradicional)

Implementado em `schedulers/priority.h` / `schedulers/priority.cc` (`algorithms::PRIO`).

## Regra

- **Preemptivo**; `prioridade = 1` é a maior.
- Escolhe a menor prioridade numérica; empate por chegada.
- Só interrompe o processo atual por prioridade **estritamente** maior.
- Sem envelhecimento (o enunciado não pede): processos de prioridade baixa
  podem esperar indefinidamente se sempre chegar alguém mais importante.

## Caso base

```
P1[0,1) S[1,2) P2[2,6) S[6,7) P1[7,8) P1![8,11) S[11,12) P3[12,14)
```

- t=1: P2 (prioridade 1) chega e interrompe P1 (prioridade 2).
- t=3: P3 (prioridade 3) chega, mas não interrompe P2.
- P1 retoma em 7 e termina em 11, depois do deadline 8.
