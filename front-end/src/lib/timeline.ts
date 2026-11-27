import type { SimEvent, SimResult } from "./types";

export type ProcessStatus = "nao_chegou" | "pronto" | "executando" | "carregando" | "bloqueado" | "terminado";

export interface ProcessSnapshot {
  id: string;
  status: ProcessStatus;
  executed: number;
  remaining: number;
}

export interface Snapshot {
  t: number;
  cpu: "execucao" | "sobrecarga" | "ociosa" | "fim";
  running: string | null; // em execução, ou o processo cujo contexto está sendo carregado
  late: boolean;
  ready: string[];
  processes: ProcessSnapshot[];
  events: SimEvent[]; // eventos que já aconteceram até t
}

// Estado do sistema no instante t (início da unidade [t, t+1)), reconstruído a
// partir da saída do motor. A fila de prontos vem dos eventos reais do back-end,
// não é adivinhada.
export function snapshotAt(r: SimResult, t: number): Snapshot {
  const slot = r.gantt.find((s) => s.inicio <= t && t < s.fim);
  const events = r.eventos.filter((e) => e.t <= t);
  const last = events[events.length - 1];

  const loading = slot?.tipo === "sobrecarga" ? slot.processo : null;
  let ready = last ? [...last.fila] : [];
  if (loading) {
    // durante a sobrecarga o processo escolhido já saiu da fila
    ready = ready.filter((id) => id !== loading);
  }

  const processes = r.processos.map((p): ProcessSnapshot => {
    let executed = 0;
    for (const s of r.gantt) {
      if (s.tipo === "execucao" && s.processo === p.id) {
        executed += Math.max(0, Math.min(s.fim, t) - s.inicio);
      }
    }

    let status: ProcessStatus;
    if (t < p.chegada) {
      status = "nao_chegou";
    } else if (t >= p.termino) {
      status = "terminado";
    } else if (slot?.processo === p.id && slot.tipo === "execucao") {
      status = "executando";
    } else if (loading === p.id) {
      status = "carregando";
    } else if (r.bloqueios.some((b) => b.processo === p.id && b.inicio <= t && t < b.fim)) {
      status = "bloqueado";
    } else {
      status = "pronto";
    }
    return { id: p.id, status, executed, remaining: p.execucao - executed };
  });

  return {
    t,
    cpu: slot ? (slot.tipo === "disco" ? "ociosa" : slot.tipo) : "fim",
    running: slot?.processo ?? null,
    late: slot?.estouro ?? false,
    ready,
    processes,
    events,
  };
}
