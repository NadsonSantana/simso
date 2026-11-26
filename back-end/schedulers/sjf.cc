#include "sjf.h"

bool SJFScheduler::before(const process_runtime &a, const process_runtime &b, int /*now*/) const {
  // usa o tempo restante: para quem nunca executou, é o próprio tempo de execução;
  // para quem voltou do disco (memória virtual), é o que ainda falta
  if (a.remaining != b.remaining) {
    return a.remaining < b.remaining;
  }
  return arrival_order(a, b);
}
