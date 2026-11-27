import type { ProcessInput, SimInput } from "./types";

// os mesmos arquivos usados pela linha de comando e pelos testes (casos/*.json)
const files = import.meta.glob("../../../casos/*.json", { eager: true, import: "default" }) as Record<
  string,
  Partial<SimInput> & { processos: Array<Partial<ProcessInput> & { id: string | number }> }
>;

export const DEFAULT_INPUT: SimInput = {
  quantum: 2,
  sobrecarga_contexto: 1,
  sobrecarga_modo: "troca",
  custo_disco: 0,
  seed: 42,
  memoria_virtual: false,
  molduras: 0,
  substituicao: "LRU",
  fatia_cfs: 1,
  processos: [],
};

const LABELS: Record<string, string> = {
  caso_base: "Caso base do enunciado",
  caso_ociosidade: "Caso com ociosidade",
  caso_vm: "Caso com memória virtual",
  caso_deadlines: "Caso com deadlines apertados",
};

export interface Preset {
  key: string;
  label: string;
  input: SimInput;
}

function normalize(raw: (typeof files)[string]): SimInput {
  const processos = raw.processos.map((p) => ({
    id: String(p.id),
    chegada: p.chegada ?? 0,
    execucao: p.execucao ?? 1,
    deadline: p.deadline ?? 0,
    prioridade: p.prioridade ?? 1,
    num_paginas: p.num_paginas ?? 0,
  }));
  const custo = raw.custo_disco ?? 0;
  return {
    ...DEFAULT_INPUT,
    ...raw,
    // mesma regra do back-end: memória virtual ligada se há custo de disco e páginas
    memoria_virtual: raw.memoria_virtual ?? (custo > 0 && processos.some((p) => p.num_paginas > 0)),
    processos,
  };
}

export const PRESETS: Preset[] = Object.entries(files)
  .map(([path, raw]) => {
    const key = path.split("/").pop()!.replace(".json", "");
    return { key, label: LABELS[key] ?? key, input: normalize(raw) };
  })
  .sort((a, b) => Object.keys(LABELS).indexOf(a.key) - Object.keys(LABELS).indexOf(b.key));
