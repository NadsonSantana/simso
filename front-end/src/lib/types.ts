// Formato de entrada: o mesmo dos arquivos de casos/ (veja README.md)
export interface ProcessInput {
  id: string;
  chegada: number;
  execucao: number;
  deadline: number;
  prioridade: number;
  num_paginas: number;
}

export interface SimInput {
  quantum: number;
  sobrecarga_contexto: number;
  sobrecarga_modo: "troca" | "preempcao";
  custo_disco: number;
  seed: number;
  memoria_virtual: boolean;
  molduras: number; // 0 = automático
  substituicao: "LRU" | "FIFO";
  fatia_cfs: number;
  processos: ProcessInput[];
}

// Formato de saída: report::to_json (back-end/output/report.cc)
export type SegmentKind = "execucao" | "sobrecarga" | "ociosa" | "disco";

export interface Segment {
  inicio: number;
  fim: number;
  tipo: SegmentKind;
  processo: string | null;
  estouro: boolean;
}

export type EventType =
  | "CHEGADA"
  | "DESPACHO"
  | "PREEMPCAO"
  | "TERMINO"
  | "ESTOURO"
  | "PAGE_FAULT"
  | "PAGINA_OK"
  | "OCIOSA";

export interface SimEvent {
  t: number;
  tipo: EventType;
  processo: string | null;
  detalhe: string;
  fila: string[];
}

export interface ProcessResult {
  id: string;
  chegada: number;
  execucao: number;
  deadline: number;
  prioridade: number;
  inicios: number[];
  termino: number;
  espera: number;
  turnaround: number;
  resposta: number;
  deadline_ok: boolean;
  page_faults: number;
  tempo_bloqueado: number;
}

export interface Summary {
  tempo_total: number;
  espera_media: number;
  turnaround_medio: number;
  resposta_media: number;
  throughput: number;
  ociosa_pct: number;
  ociosa_sem_processo_pct: number;
  sobrecarga_pct: number;
  trocas_de_contexto: number;
  preempcoes: number;
  deadlines_perdidos: number;
  page_faults: number;
}

export interface SimResult {
  algoritmo: string;
  configuracao: {
    quantum: number;
    sobrecarga_contexto: number;
    sobrecarga_modo: "troca" | "preempcao";
    custo_disco: number;
    seed: number;
    memoria_virtual: boolean;
    molduras: number;
    substituicao: "LRU" | "FIFO";
    fatia_cfs: number;
  };
  gantt: Segment[];
  bloqueios: Segment[];
  processos: ProcessResult[];
  resumo: Summary;
  eventos: SimEvent[];
}
