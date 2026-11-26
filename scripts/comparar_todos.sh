#!/bin/sh
# Roda todos os casos de casos/ com os 7 algoritmos e grava as saídas em out/.
# Uso: sh scripts/comparar_todos.sh [caminho/do/simso]
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SIMSO="${1:-$ROOT/back-end/build/linux/simso}"
OUT="$ROOT/out"
mkdir -p "$OUT"

for caso in "$ROOT"/casos/*.json; do
  nome="$(basename "$caso" .json)"
  "$SIMSO" --alg all --input "$caso" \
    --gantt "$OUT/$nome/gantt.png" --log "$OUT/$nome/eventos.log" \
    --csv "$OUT/$nome/tabela.csv" --json "$OUT/$nome/resultado.json" > "$OUT/$nome.txt"
  echo "ok: $nome -> out/$nome.txt e out/$nome/"
done

# memória virtual: o mesmo caso sem VM, para medir o impacto
"$SIMSO" --alg all --input "$ROOT/casos/caso_vm.json" --no-vm \
  --gantt "$OUT/caso_vm_sem_vm/gantt.png" > "$OUT/caso_vm_sem_vm.txt"
echo "ok: caso_vm sem memória virtual -> out/caso_vm_sem_vm.txt"
