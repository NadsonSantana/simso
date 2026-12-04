# Resultados esperados

Gantt e métricas de cada algoritmo em cada caso de `casos/`, gerados pelo próprio
simulador com `python3 scripts/gerar_esperados.py` (ou `make esperados` em `back-end/`).
Os Gantts do caso base foram conferidos à mão e estão fixados em `back-end/tests/test_policies.cc`.

Notação do Gantt em texto: `P1[0,5)` = P1 executa de 0 a 5; `P1![8,9)` = execução depois do deadline;
`S[5,6)` = sobrecarga de contexto; `-[2,5)` = CPU ociosa. Nas imagens: verde = execução,
vermelho listrado = sobrecarga, cinza = estouro de deadline, linha tracejada = deadline absoluto.

## Caso base do enunciado (sem memória virtual)

Entrada: `casos/caso_base.json` · quantum = 2 · sobrecarga = 1

| Processo | Chegada | Execução | Deadline | Prioridade |
| --- | --- | --- | --- | --- |
| P1 | 0 | 5 | 8 | 2 |
| P2 | 1 | 4 | 12 | 1 |
| P3 | 3 | 2 | 20 | 3 |

**Métricas médias**

| Algoritmo | Espera | Turnaround | Resposta | Throughput | CPU ociosa | Trocas | Preempções | Deadlines perdidos | Tempo total |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| FIFO | 4,33 | 8,00 | 4,33 | 0,231 | 15,4% | 2 | 0 | 0 de 3 | 13 |
| SJF | 3,67 | 7,33 | 3,67 | 0,231 | 15,4% | 2 | 0 | 1 de 3 | 13 |
| RR | 8,67 | 12,33 | 2,67 | 0,188 | 31,2% | 5 | 3 | 2 de 3 | 16 |
| PRIO | 5,33 | 9,00 | 3,33 | 0,214 | 21,4% | 3 | 1 | 1 de 3 | 14 |
| EDF | 4,33 | 8,00 | 4,33 | 0,231 | 15,4% | 2 | 0 | 0 de 3 | 13 |
| CFS | 14,00 | 17,67 | 3,33 | 0,143 | 47,6% | 10 | 8 | 2 de 3 | 21 |
| FUZZY | 6,33 | 10,00 | 3,00 | 0,200 | 26,7% | 4 | 2 | 1 de 3 | 15 |

**Gantt esperado**

### FIFO

```
P1[0,5) S[5,6) P2[6,10) S[10,11) P3[11,13)
```

![Gantt FIFO · caso_base](caso_base/fifo.svg)

### SJF

```
P1[0,5) S[5,6) P3[6,8) S[8,9) P2[9,12) P2![12,13)
```

![Gantt SJF · caso_base](caso_base/sjf.svg)

### RR

```
P1[0,2) S[2,3) P2[3,5) S[5,6) P1[6,8) S[8,9) P3[9,11) S[11,12) P2![12,14) S[14,15) P1![15,16)
```

![Gantt RR · caso_base](caso_base/rr.svg)

### PRIO

```
P1[0,1) S[1,2) P2[2,6) S[6,7) P1[7,8) P1![8,11) S[11,12) P3[12,14)
```

![Gantt PRIO · caso_base](caso_base/prio.svg)

### EDF

```
P1[0,5) S[5,6) P2[6,10) S[10,11) P3[11,13)
```

![Gantt EDF · caso_base](caso_base/edf.svg)

### CFS

```
P1[0,1) S[1,2) P2[2,3) S[3,4) P1[4,5) S[5,6) P2[6,7) S[7,8) P1![8,9) S[9,10) P2[10,11) S[11,12) P3[12,13) S[13,14) P1![14,15) S[15,16) P2![16,17) S[17,18) P3[18,19) S[19,20) P1![20,21)
```

![Gantt CFS · caso_base](caso_base/cfs.svg)

### FUZZY

```
P1[0,2) S[2,3) P2[3,7) S[7,8) P1![8,9) S[9,10) P3[10,12) S[12,13) P1![13,15)
```

![Gantt FUZZY · caso_base](caso_base/fuzzy.svg)

## Caso com ociosidade: processos chegam espaçados

Entrada: `casos/caso_ociosidade.json` · quantum = 2 · sobrecarga = 1

| Processo | Chegada | Execução | Deadline | Prioridade |
| --- | --- | --- | --- | --- |
| P1 | 0 | 2 | 5 | 2 |
| P2 | 5 | 3 | 10 | 1 |
| P3 | 12 | 1 | 15 | 3 |
| P4 | 13 | 4 | 22 | 1 |

**Métricas médias**

| Algoritmo | Espera | Turnaround | Resposta | Throughput | CPU ociosa | Trocas | Preempções | Deadlines perdidos | Tempo total |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| FIFO | 0,25 | 2,75 | 0,25 | 0,222 | 44,4% | 1 | 0 | 0 de 4 | 18 |
| SJF | 0,25 | 2,75 | 0,25 | 0,222 | 44,4% | 1 | 0 | 0 de 4 | 18 |
| RR | 0,25 | 2,75 | 0,25 | 0,222 | 44,4% | 1 | 0 | 0 de 4 | 18 |
| PRIO | 0,25 | 2,75 | 0,25 | 0,222 | 44,4% | 1 | 0 | 0 de 4 | 18 |
| EDF | 0,25 | 2,75 | 0,25 | 0,222 | 44,4% | 1 | 0 | 0 de 4 | 18 |
| CFS | 0,25 | 2,75 | 0,25 | 0,222 | 44,4% | 1 | 0 | 0 de 4 | 18 |
| FUZZY | 0,25 | 2,75 | 0,25 | 0,222 | 44,4% | 1 | 0 | 0 de 4 | 18 |

**Gantt esperado**

### FIFO

```
P1[0,2) -[2,5) P2[5,8) -[8,12) P3[12,13) S[13,14) P4[14,18)
```

![Gantt FIFO · caso_ociosidade](caso_ociosidade/fifo.svg)

### SJF

```
P1[0,2) -[2,5) P2[5,8) -[8,12) P3[12,13) S[13,14) P4[14,18)
```

![Gantt SJF · caso_ociosidade](caso_ociosidade/sjf.svg)

### RR

```
P1[0,2) -[2,5) P2[5,8) -[8,12) P3[12,13) S[13,14) P4[14,18)
```

![Gantt RR · caso_ociosidade](caso_ociosidade/rr.svg)

### PRIO

```
P1[0,2) -[2,5) P2[5,8) -[8,12) P3[12,13) S[13,14) P4[14,18)
```

![Gantt PRIO · caso_ociosidade](caso_ociosidade/prio.svg)

### EDF

```
P1[0,2) -[2,5) P2[5,8) -[8,12) P3[12,13) S[13,14) P4[14,18)
```

![Gantt EDF · caso_ociosidade](caso_ociosidade/edf.svg)

### CFS

```
P1[0,2) -[2,5) P2[5,8) -[8,12) P3[12,13) S[13,14) P4[14,18)
```

![Gantt CFS · caso_ociosidade](caso_ociosidade/cfs.svg)

### FUZZY

```
P1[0,2) -[2,5) P2[5,8) -[8,12) P3[12,13) S[13,14) P4[14,18)
```

![Gantt FUZZY · caso_ociosidade](caso_ociosidade/fuzzy.svg)

## Caso com deadlines apertados

Entrada: `casos/caso_deadlines.json` · quantum = 3 · sobrecarga = 1

| Processo | Chegada | Execução | Deadline | Prioridade |
| --- | --- | --- | --- | --- |
| P1 | 0 | 8 | 30 | 3 |
| P2 | 1 | 3 | 6 | 2 |
| P3 | 2 | 4 | 12 | 1 |
| P4 | 4 | 2 | 9 | 4 |
| P5 | 6 | 5 | 16 | 2 |

**Métricas médias**

| Algoritmo | Espera | Turnaround | Resposta | Throughput | CPU ociosa | Trocas | Preempções | Deadlines perdidos | Tempo total |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| FIFO | 9,60 | 14,00 | 9,60 | 0,192 | 15,4% | 4 | 0 | 4 de 5 | 26 |
| SJF | 9,00 | 13,40 | 9,00 | 0,192 | 15,4% | 4 | 0 | 4 de 5 | 26 |
| RR | 14,20 | 18,60 | 6,80 | 0,167 | 26,7% | 8 | 4 | 4 de 5 | 30 |
| PRIO | 10,80 | 15,20 | 6,20 | 0,179 | 21,4% | 6 | 2 | 3 de 5 | 28 |
| EDF | 7,40 | 11,80 | 3,60 | 0,185 | 18,5% | 5 | 1 | 2 de 5 | 27 |
| CFS | 22,40 | 26,80 | 7,80 | 0,116 | 48,8% | 21 | 17 | 5 de 5 | 43 |
| FUZZY | 9,20 | 13,60 | 3,00 | 0,179 | 21,4% | 6 | 2 | 1 de 5 | 28 |

**Gantt esperado**

### FIFO

```
P1[0,8) S[8,9) P2![9,12) S[12,13) P3![13,17) S[17,18) P4![18,20) S[20,21) P5![21,26)
```

![Gantt FIFO · caso_deadlines](caso_deadlines/fifo.svg)

### SJF

```
P1[0,8) S[8,9) P4![9,11) S[11,12) P2![12,15) S[15,16) P3![16,20) S[20,21) P5![21,26)
```

![Gantt SJF · caso_deadlines](caso_deadlines/sjf.svg)

### RR

```
P1[0,3) S[3,4) P2[4,6) P2![6,7) S[7,8) P3[8,11) S[11,12) P1[12,15) S[15,16) P4![16,18) S[18,19) P5![19,22) S[22,23) P3![23,24) S[24,25) P1[25,27) S[27,28) P5![28,30)
```

![Gantt RR · caso_deadlines](caso_deadlines/rr.svg)

### PRIO

```
P1[0,1) S[1,2) P2[2,3) S[3,4) P3[4,8) S[8,9) P2![9,11) S[11,12) P5[12,16) P5![16,17) S[17,18) P1[18,25) S[25,26) P4![26,28)
```

![Gantt PRIO · caso_deadlines](caso_deadlines/prio.svg)

### EDF

```
P1[0,1) S[1,2) P2[2,5) S[5,6) P4[6,8) S[8,9) P3[9,12) P3![12,13) S[13,14) P5[14,16) P5![16,19) S[19,20) P1[20,27)
```

![Gantt EDF · caso_deadlines](caso_deadlines/edf.svg)

### CFS

```
P1[0,1) S[1,2) P2[2,3) S[3,4) P1[4,5) S[5,6) P3[6,7) S[7,8) P2![8,9) S[9,10) P3[10,11) S[11,12) P1[12,13) S[13,14) P2![14,15) S[15,16) P3![16,17) S[17,18) P4![18,19) S[19,20) P1[20,21) S[21,22) P3![22,23) S[23,24) P4![24,25) S[25,26) P5![26,27) S[27,28) P1[28,29) S[29,30) P5![30,31) S[31,32) P1![32,33) S[33,34) P5![34,35) S[35,36) P1![36,37) S[37,38) P5![38,39) S[39,40) P1![40,41) S[41,42) P5![42,43)
```

![Gantt CFS · caso_deadlines](caso_deadlines/cfs.svg)

### FUZZY

```
P1[0,1) S[1,2) P2[2,5) S[5,6) P4[6,8) S[8,9) P3[9,10) S[10,11) P5[11,16) S[16,17) P1[17,24) S[24,25) P3![25,28)
```

![Gantt FUZZY · caso_deadlines](caso_deadlines/fuzzy.svg)

## Caso com memória virtual (bônus): num_paginas e custo_disco = 3

Entrada: `casos/caso_vm.json` · quantum = 2 · sobrecarga = 1 · custo_disco = 3 · 7 molduras LRU

| Processo | Chegada | Execução | Deadline | Prioridade |
| --- | --- | --- | --- | --- |
| P1 | 0 | 5 | 8 | 2 |
| P2 | 1 | 4 | 12 | 1 |
| P3 | 3 | 6 | 14 | 3 |

**Métricas médias**

| Algoritmo | Espera | Turnaround | Resposta | Throughput | CPU ociosa | Trocas | Preempções | Deadlines perdidos | Tempo total | Page faults |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| FIFO | 14,33 | 19,33 | 7,67 | 0,107 | 46,4% | 7 | 0 | 3 de 3 | 28 | 8 |
| SJF | 14,33 | 19,33 | 7,67 | 0,107 | 46,4% | 7 | 0 | 3 de 3 | 28 | 8 |
| RR | 22,33 | 27,33 | 5,00 | 0,097 | 51,6% | 12 | 4 | 3 de 3 | 31 | 9 |
| PRIO | 16,33 | 21,33 | 6,00 | 0,100 | 50,0% | 8 | 2 | 3 de 3 | 30 | 8 |
| EDF | 16,00 | 21,00 | 7,33 | 0,100 | 50,0% | 8 | 2 | 3 de 3 | 30 | 8 |
| CFS | 21,67 | 26,67 | 6,33 | 0,088 | 55,9% | 13 | 6 | 3 de 3 | 34 | 8 |
| FUZZY | 16,33 | 21,33 | 6,00 | 0,100 | 50,0% | 9 | 2 | 3 de 3 | 30 | 8 |

**Gantt esperado**

### FIFO

```
-[0,3) P1[3,4) S[4,5) P2[5,7) S[7,8) P1![8,9) S[9,10) S[10,11) P2[11,12) S[12,13) P1![13,16) S[16,17) P2![17,18) S[18,19) P3![19,21) -[21,24) P3![24,28)
```

![Gantt FIFO · caso_vm](caso_vm/fifo.svg)

### SJF

```
-[0,3) P1[3,4) S[4,5) P2[5,7) S[7,8) P1![8,9) S[9,10) S[10,11) P2[11,12) S[12,13) P1![13,16) S[16,17) P2![17,18) S[18,19) P3![19,21) -[21,24) P3![24,28)
```

![Gantt SJF · caso_vm](caso_vm/sjf.svg)

### RR

```
-[0,3) S[3,4) P1[4,5) S[5,6) P2[6,8) S[8,9) P3[9,11) S[11,12) P1![12,13) S[13,14) S[14,15) -[15,16) P1![16,18) S[18,19) P2![19,20) S[20,21) P3![21,23) S[23,24) S[24,25) P2![25,26) S[26,27) P3![27,29) S[29,30) P1![30,31)
```

![Gantt RR · caso_vm](caso_vm/rr.svg)

### PRIO

```
-[0,3) P1[3,4) S[4,5) P2[5,7) S[7,8) S[8,9) -[9,10) P2[10,11) S[11,12) P1![12,13) S[13,14) P3![14,15) S[15,16) P2![16,17) S[17,18) P1![18,21) S[21,22) P3![22,23) -[23,26) P3![26,30)
```

![Gantt PRIO · caso_vm](caso_vm/prio.svg)

### EDF

```
-[0,3) P1[3,4) S[4,5) P2[5,7) S[7,8) P1![8,9) S[9,10) S[10,11) -[11,12) P1![12,15) S[15,16) P2![16,17) S[17,18) P3![18,20) S[20,21) P2![21,22) S[22,23) -[23,26) P3![26,30)
```

![Gantt EDF · caso_vm](caso_vm/edf.svg)

### CFS

```
-[0,3) P1[3,4) S[4,5) P2[5,6) S[6,7) S[7,8) P2[8,9) S[9,10) S[10,11) P1![11,12) S[12,13) P2![13,14) S[14,15) P3![15,16) S[16,17) P1![17,19) S[19,20) S[20,21) P3![21,22) S[22,23) P1![23,24) S[24,25) P2![25,26) S[26,27) -[27,30) P3![30,34)
```

![Gantt CFS · caso_vm](caso_vm/cfs.svg)

### FUZZY

```
-[0,3) P1[3,4) S[4,5) P2[5,7) S[7,8) S[8,9) P1![9,10) S[10,11) P2[11,12) S[12,13) S[13,14) P3![14,15) S[15,16) P2![16,17) S[17,18) P1![18,21) S[21,22) P3![22,23) -[23,26) P3![26,30)
```

![Gantt FUZZY · caso_vm](caso_vm/fuzzy.svg)

## O mesmo caso de memória virtual, com a memória virtual desligada

Entrada: `casos/caso_vm.json` com `--no-vm` · quantum = 2 · sobrecarga = 1

| Processo | Chegada | Execução | Deadline | Prioridade |
| --- | --- | --- | --- | --- |
| P1 | 0 | 5 | 8 | 2 |
| P2 | 1 | 4 | 12 | 1 |
| P3 | 3 | 6 | 14 | 3 |

**Métricas médias**

| Algoritmo | Espera | Turnaround | Resposta | Throughput | CPU ociosa | Trocas | Preempções | Deadlines perdidos | Tempo total |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| FIFO | 4,33 | 9,33 | 4,33 | 0,176 | 11,8% | 2 | 0 | 1 de 3 | 17 |
| SJF | 4,33 | 9,33 | 4,33 | 0,176 | 11,8% | 2 | 0 | 1 de 3 | 17 |
| RR | 10,67 | 15,67 | 2,67 | 0,143 | 28,6% | 6 | 4 | 3 de 3 | 21 |
| PRIO | 5,33 | 10,33 | 3,33 | 0,167 | 16,7% | 3 | 1 | 2 de 3 | 18 |
| EDF | 4,33 | 9,33 | 4,33 | 0,176 | 11,8% | 2 | 0 | 1 de 3 | 17 |
| CFS | 15,00 | 20,00 | 3,33 | 0,115 | 42,3% | 11 | 9 | 3 de 3 | 26 |
| FUZZY | 4,33 | 9,33 | 4,33 | 0,176 | 11,8% | 2 | 0 | 1 de 3 | 17 |

**Gantt esperado**

### FIFO

```
P1[0,5) S[5,6) P2[6,10) S[10,11) P3[11,14) P3![14,17)
```

![Gantt FIFO · caso_vm_sem_vm](caso_vm_sem_vm/fifo.svg)

### SJF

```
P1[0,5) S[5,6) P2[6,10) S[10,11) P3[11,14) P3![14,17)
```

![Gantt SJF · caso_vm_sem_vm](caso_vm_sem_vm/sjf.svg)

### RR

```
P1[0,2) S[2,3) P2[3,5) S[5,6) P1[6,8) S[8,9) P3[9,11) S[11,12) P2![12,14) S[14,15) P1![15,16) S[16,17) P3![17,21)
```

![Gantt RR · caso_vm_sem_vm](caso_vm_sem_vm/rr.svg)

### PRIO

```
P1[0,1) S[1,2) P2[2,6) S[6,7) P1[7,8) P1![8,11) S[11,12) P3[12,14) P3![14,18)
```

![Gantt PRIO · caso_vm_sem_vm](caso_vm_sem_vm/prio.svg)

### EDF

```
P1[0,5) S[5,6) P2[6,10) S[10,11) P3[11,14) P3![14,17)
```

![Gantt EDF · caso_vm_sem_vm](caso_vm_sem_vm/edf.svg)

### CFS

```
P1[0,1) S[1,2) P2[2,3) S[3,4) P1[4,5) S[5,6) P2[6,7) S[7,8) P1![8,9) S[9,10) P2[10,11) S[11,12) P3[12,13) S[13,14) P1![14,15) S[15,16) P2![16,17) S[17,18) P3![18,19) S[19,20) P1![20,21) S[21,22) P3![22,26)
```

![Gantt CFS · caso_vm_sem_vm](caso_vm_sem_vm/cfs.svg)

### FUZZY

```
P1[0,5) S[5,6) P2[6,10) S[10,11) P3[11,14) P3![14,17)
```

![Gantt FUZZY · caso_vm_sem_vm](caso_vm_sem_vm/fuzzy.svg)
