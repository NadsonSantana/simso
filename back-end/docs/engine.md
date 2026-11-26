# Motor de simulação

Implementado em `internals/engine.h` / `internals/engine.cc`.

## 1. Ideia geral

No `trabalho-so-2026.1`, cada algoritmo tinha o próprio laço de tempo e
cobrava sobrecarga do seu jeito: o FIFO e o SJF nunca cobravam, o Round-Robin
cobrava até quando o mesmo processo voltava para a CPU e a Prioridade só
cobrava em preempção. Por isso as métricas de algoritmos diferentes não eram
comparáveis.

Aqui existe **um único motor**. Ele controla o relógio, as chegadas, a CPU
ociosa, a sobrecarga de contexto e a memória virtual. A política
(`schedulers/`) só responde a duas perguntas:

- `pick_next`: quem executa agora?
- `should_preempt`: o processo na CPU deve sair agora?

## 2. Tempo discreto

O relógio avança de 1 em 1 unidade (u.t.). Cada unidade da CPU é de um destes
tipos:

| Tipo       | Gantt     | Significado                                 |
|------------|-----------|---------------------------------------------|
| `RUN`      | verde     | processo executando                         |
| `RUN` late | cinza     | executando depois do deadline (`t >= deadline`) |
| `OVERHEAD` | vermelho  | sobrecarga de contexto (conta como CPU ociosa) |
| `IDLE`     | claro     | nenhum processo pronto                      |

## 3. Laço principal

```
enquanto houver processo não terminado:
  admitir as chegadas em t; acordar quem esperava o disco
  1. se a política é preemptiva e should_preempt(rodando):
       rodando volta para a fila; preempções++
  2. se a CPU está livre:
       próximo = pick_next(t)
       se ninguém → IDLE; t++; continua
       se a CPU passa direto de outro processo para este:
         trocas++; sobrecarga_contexto unidades de OVERHEAD
         (admitindo chegadas a cada unidade)
  3. memória virtual: se a página não está carregada → page fault,
     o processo bloqueia por custo_disco e a CPU fica livre
  4. RUN por 1 u.t.; restante--; on_tick; t++
     se restante == 0 → término (e estouro se término > deadline)
```

## 4. Regras de troca de contexto

- Há troca quando a CPU passa **diretamente** de um processo para outro
  diferente: por preempção, por término ou por page fault.
- Com `sobrecarga_modo = "troca"` (padrão), toda troca custa
  `sobrecarga_contexto`. Com `"preempcao"`, só as trocas por preempção custam.
- Depois de CPU ociosa não há troca: o contexto é carregado durante a ociosidade.
- Se o mesmo processo continua (ex.: RR sem ninguém na fila), não há troca.
- A sobrecarga, uma vez iniciada, vale para o processo já escolhido: quem
  chega durante ela só disputa a CPU no próximo instante de decisão.

## 5. Desempate

Em qualquer empate: menor chegada e, depois, a posição na entrada. Com isso,
a mesma entrada sempre gera a mesma saída.

## 6. Métricas (`internals/metrics.cc`)

| Métrica              | Fórmula                                            |
|----------------------|----------------------------------------------------|
| turnaround           | término − chegada                                  |
| espera               | turnaround − execução (inclui a espera pelo disco) |
| resposta             | primeiro início − chegada                          |
| throughput           | processos / tempo total                            |
| % CPU ociosa         | (ociosa + sobrecarga) / tempo total                |
| trocas de contexto   | trocas entre processos diferentes                  |
| preempções           | interrupções decididas pela política               |
