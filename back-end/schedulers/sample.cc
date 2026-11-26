#include "sample.h"

// Para criar um algoritmo novo:
//
// 1. Copie sample.h/sample.cc com o nome do algoritmo.
// 2. Escreva before(): true se "a" deve executar antes de "b".
//    Use arrival_order(a, b) no desempate para o resultado ser determinístico.
// 3. Se for preemptivo, escreva should_preempt(): true se o processo na CPU
//    deve sair agora. Use peek(now) para ver o melhor candidato da fila.
// 4. Adicione o enum em internals/algorithms.h e o case em make_policy (policy.cc).
//
// O motor (internals/engine.cc) cuida do resto: relógio, chegadas, CPU ociosa,
// sobrecarga de contexto, memória virtual e coleta das métricas.
//
// Campos úteis de process_runtime:
//
// spec.arrival / spec.burst / spec.priority / spec.deadline -> dados de entrada
// remaining   -> tempo de CPU que ainda falta
// ready_since -> instante em que entrou na fila de prontos
// slice_used  -> unidades executadas desde o último despacho
// vruntime    -> livre para uso (o CFS-Sim guarda o tempo virtual aqui)

bool SampleScheduler::before(const process_runtime &a, const process_runtime &b, int /*now*/) const {
  // exemplo: menor tempo restante primeiro (SRTF)
  if (a.remaining != b.remaining) {
    return a.remaining < b.remaining;
  }
  return arrival_order(a, b);
}

bool SampleScheduler::should_preempt(process_runtime &running, int now) {
  // exemplo: interrompe se alguém da fila termina antes
  process_runtime *best = peek(now);
  return best && best->remaining < running.remaining;
}
