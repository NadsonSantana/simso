# Testando o SimSO

## Testes automáticos

```bash
cd back-end
make test
```

Os testes ficam em `back-end/tests/` e usam o doctest:

| Arquivo | O que confere |
|---------|---------------|
| `test_policies.cc` | Gantt do caso base para cada algoritmo, conferido à mão (o raciocínio está em `docs/<algoritmo>.md`) |
| `test_engine.cc` | CPU ociosa, estouro de deadline, sobrecarga zero, e invariantes em 120 casos aleatórios × 7 algoritmos |
| `test_cfs.cc` | peso 1.25^(p−1), vruntime final, empate sem preempção, efeito da `fatia_cfs` |
| `test_fuzzy.cc` | urgência, histerese e desempenho no caso de deadlines |
| `test_vm.cc` | mesmos acessos para todos os algoritmos, faltas só na primeira vez com memória de sobra, bloqueio de `custo_disco` |
| `test_payload.cc` | validação da entrada, casos de `casos/` e formato das saídas |

Para rodar só um grupo: `./build/linux/simso_tests -tc="CFS*"`.

### Invariantes conferidos em todos os casos aleatórios

- a linha da CPU cobre `[0, tempo total)` sem buracos;
- cada processo executa exatamente o seu tempo de execução, nunca antes de chegar;
- `espera = turnaround − execução` e espera ≥ 0;
- cada trecho de sobrecarga corresponde a uma troca de contexto;
- a mesma entrada gera exatamente a mesma saída.

## Casos do enunciado

```bash
cd back-end
make casos
```

Grava em `out/` a saída de terminal (`<caso>.txt`) e, em `out/<caso>/`, o
Gantt, o log, o CSV e o JSON de cada algoritmo. Também roda `caso_vm.json`
sem memória virtual (`out/caso_vm_sem_vm.txt`) para medir o impacto dela.

## Demonstração passo a passo

```bash
./back-end/build/linux/simso --alg rr --input casos/caso_base.json --delay 400
```
