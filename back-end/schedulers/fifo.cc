#include "fifo.h"

bool FIFOScheduler::before(const process_runtime &a, const process_runtime &b, int /*now*/) const {
  // menor instante de chegada primeiro; quem volta do disco mantém a chegada original
  return arrival_order(a, b);
}
