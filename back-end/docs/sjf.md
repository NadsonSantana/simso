# SJF — Shortest Job First

Implementado em `schedulers/sjf.h` / `schedulers/sjf.cc` (`algorithms::SJF`).

## Regra

- **Não preemptivo.**
- Escolhe o processo pronto com **menor tempo restante**. Para quem nunca
  executou, é o próprio tempo de execução; para quem voltou do disco
  (memória virtual), é o que ainda falta.
- Empate: menor chegada, depois a posição na entrada.

## Caso base

```
P1[0,5) S[5,6) P3[6,8) S[8,9) P2[9,12) P2![12,13)
```

- t=0: só P1 está pronto e executa até o fim.
- t=5: P3 (2) é mais curto que P2 (4): P3 primeiro.
- P2 termina em 13 e estoura o deadline 12: a unidade [12,13) fica cinza.

O SJF tem a menor espera média do caso (3.67), mas perde o deadline de P2.
