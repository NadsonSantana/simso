# FIFO / FCFS — First Come, First Served

Implementado em `schedulers/fifo.h` / `schedulers/fifo.cc` (`algorithms::FIFO`).

## Regra

- **Não preemptivo:** depois de escolhido, o processo executa até terminar.
  Ele só sai antes se sofrer page fault (bloqueio, não preempção).
- Escolhe o processo pronto com **menor chegada**; empate pela posição na entrada.
- Quem volta do disco mantém a chegada original, então volta para a frente da fila.

## Caso base (quantum=2, sobrecarga=1)

```
P1[0,5) S[5,6) P2[6,10) S[10,11) P3[11,13)
```

- t=0: só P1 chegou e executa até 5.
- t=5: P2 (chegada 1) vem antes de P3 (chegada 3); troca → sobrecarga em [5,6).
- t=10: P2 termina; troca para P3 → sobrecarga em [10,11).

Espera: P1=0, P2=5, P3=8 (média 4.33). Nenhum deadline estoura.
