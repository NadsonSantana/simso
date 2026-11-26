# CFS-Sim — Completely Fair Scheduler simplificado

Implementado em `schedulers/cfs.h` / `schedulers/cfs.cc` (`algorithms::CFS`).

## Regras do enunciado e onde estão no código

| Regra | Código |
|-------|--------|
| 1. Ao chegar, `vruntime = tempo_atual` | `CFSScheduler::on_arrival` |
| 2. A cada Δt, `vruntime += Δt × 1.25^(prioridade − 1)` | `CFSScheduler::on_tick` |
| 3. Executa o menor `vruntime` | `CFSScheduler::before` |
| 4. Novos processos entram na estrutura ordenada | `ReadyListPolicy::on_ready` |
| 5. Preempção quando outro tem `vruntime` **menor** que o atual | `CFSScheduler::should_preempt` |
| 6. Sem quantum fixo: decisão refeita a cada fatia granular | `fatia_cfs` (padrão 1) |
| 7. Mesmas métricas das outras políticas | motor comum |

| Prioridade | Peso `1.25^(p−1)` | Efeito |
|------------|-------------------|--------|
| 1 | 1.0000 | vruntime cresce no ritmo do relógio: recebe mais CPU |
| 2 | 1.2500 | cresce mais rápido |
| 3 | 1.5625 | cresce ainda mais rápido: recebe menos CPU |

Potências de 1.25 = 5/4 são exatas em `double`, então não há erro acumulado
(o repositório de referência usava `float`).

Empate de `vruntime` **não** interrompe o processo atual; entre processos da
fila, o desempate é por chegada.

## Caso base (fatia_cfs = 1, sobrecarga = 1)

```
P1[0,1) S[1,2) P2[2,3) S[3,4) P1[4,5) S[5,6) P2[6,7) S[7,8) P1![8,9) S[9,10)
P2[10,11) S[11,12) P3[12,13) S[13,14) P1![14,15) S[15,16) P2![16,17) S[17,18)
P3[18,19) S[19,20) P1![20,21)
```

| t | decisão | vruntime |
|---|---------|----------|
| 0 | P1 chega (0) e executa | P1 = 1.25 |
| 1 | P2 chega (1); 1 < 1.25 → preempção | P2 = 2 após [2,3) |
| 3 | P3 chega (3); P1 1.25 < 2 → preempção | P1 = 2.5 após [4,5) |
| 5 | P2 2 < 2.5 → preempção | P2 = 3 |
| 7 | P1 2.5 < 3 → preempção | P1 = 3.75 |
| 9 | P2 e P3 empatam em 3; P2 chegou antes | P2 = 4 |
| 11 | P3 3 < 4 | P3 = 4.5625 |
| … | … | … |

Como o enunciado prevê, cada processo aparece "intercalando execuções curtas
e frequentes". Com sobrecarga 1 e fatia 1, metade do tempo vira troca de
contexto (47.6% de CPU ociosa). Aumentar `--fatia-cfs` reduz as trocas; isso
é bom material para a análise comparativa.
