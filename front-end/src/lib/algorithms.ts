// manter esse arquivo sincronizado com
// "back-end/internals/algorithms.h"
//
export type AlgorithmId = "fifo" | "sjf" | "rr" | "prio" | "edf" | "cfs" | "fuzzy";

export interface AlgorithmInfo {
  id: AlgorithmId;
  name: string; // como o back-end devolve em "algoritmo"
  title: string;
  preemptive: boolean;
  summary: string;
  doc: string; // arquivo em back-end/docs/
  uses: Array<"quantum" | "fatia_cfs">;
}

export const ALGORITHMS: AlgorithmInfo[] = [
  {
    id: "fifo",
    name: "FIFO",
    title: "FIFO / FCFS",
    preemptive: false,
    summary: "Executa na ordem de chegada, cada processo até o fim.",
    doc: "fifo.md",
    uses: [],
  },
  {
    id: "sjf",
    name: "SJF",
    title: "SJF",
    preemptive: false,
    summary: "Escolhe o menor tempo de execução entre os prontos.",
    doc: "sjf.md",
    uses: [],
  },
  {
    id: "rr",
    name: "RR",
    title: "Round-Robin",
    preemptive: true,
    summary: "Fila circular; cada processo executa no máximo um quantum por vez.",
    doc: "rr.md",
    uses: ["quantum"],
  },
  {
    id: "prio",
    name: "PRIO",
    title: "Prioridades",
    preemptive: true,
    summary: "Executa a maior prioridade (1 = maior); interrompe quando chega alguém mais importante.",
    doc: "priority.md",
    uses: [],
  },
  {
    id: "edf",
    name: "EDF",
    title: "EDF",
    preemptive: true,
    summary: "Executa o deadline absoluto mais próximo.",
    doc: "edf.md",
    uses: [],
  },
  {
    id: "cfs",
    name: "CFS",
    title: "CFS-Sim",
    preemptive: true,
    summary: "Executa o menor vruntime; vruntime += Δt × 1.25^(prioridade − 1).",
    doc: "cfs.md",
    uses: ["fatia_cfs"],
  },
  {
    id: "fuzzy",
    name: "FUZZY",
    title: "Fuzzy (autoral)",
    preemptive: true,
    summary: "Lógica fuzzy combina folga, tempo restante, prioridade e espera numa nota de urgência.",
    doc: "fuzzy.md",
    uses: [],
  },
];

export function algorithmByName(name: string): AlgorithmInfo | undefined {
  return ALGORITHMS.find((a) => a.name === name);
}
