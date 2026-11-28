import { useEffect, useRef } from "react";
import { processColorVar } from "../lib/colors";
import type { Snapshot } from "../lib/timeline";
import type { EventType, SimResult } from "../lib/types";
import { CountUp, CpuCharacter, ProcessChip, type CpuMood } from "./playful";
import { Badge, Card, Icon, IconButton, ProgressBar, Select, type BadgeVariant } from "./slds";

const SPEEDS = [
  { value: "1000", label: "1 u.t./s" },
  { value: "500", label: "2 u.t./s" },
  { value: "250", label: "4 u.t./s" },
  { value: "100", label: "10 u.t./s" },
];

export function PlaybackControls({
  cursor,
  max,
  playing,
  speed,
  onSeek,
  onToggle,
  onSpeed,
}: {
  cursor: number;
  max: number;
  playing: boolean;
  speed: string;
  onSeek: (t: number) => void;
  onToggle: () => void;
  onSpeed: (v: string) => void;
}) {
  return (
    <div className="playback">
      <div className="slds-button-group" role="group" aria-label="Reprodução">
        <IconButton icon="jump_to_left" label="Voltar ao início" onClick={() => onSeek(0)} disabled={cursor === 0} />
        <IconButton icon="chevronleft" label="Voltar 1 u.t." onClick={() => onSeek(cursor - 1)} disabled={cursor === 0} />
        <IconButton
          icon={playing ? "pause" : "play"}
          label={playing ? "Pausar" : "Reproduzir"}
          variant="brand"
          className="play-button"
          onClick={onToggle}
        />
        <IconButton icon="chevronright" label="Avançar 1 u.t." onClick={() => onSeek(cursor + 1)} disabled={cursor >= max} />
        <IconButton icon="jump_to_right" label="Ir para o fim" onClick={() => onSeek(max)} disabled={cursor >= max} />
      </div>
      <div className="slds-slider playback-slider">
        <input
          className="slds-slider__range"
          type="range"
          min={0}
          max={max}
          value={cursor}
          aria-label="Instante da simulação"
          onChange={(e) => onSeek(e.target.valueAsNumber)}
        />
      </div>
      <span className="playback-time">
        t = <strong>{cursor}</strong> / {max}
      </span>
      <div className="playback-speed">
        <Select id="speed" value={speed} options={SPEEDS} onChange={onSpeed} />
      </div>
    </div>
  );
}

const STATUS: Record<string, { label: string; variant: BadgeVariant; icon: string }> = {
  nao_chegou: { label: "Não chegou", variant: "lightest", icon: "clock" },
  pronto: { label: "Pronto", variant: "info", icon: "routing_offline" },
  executando: { label: "Executando", variant: "success", icon: "play" },
  carregando: { label: "Carregando contexto", variant: "error", icon: "sync" },
  bloqueado: { label: "Aguardando disco", variant: "warning", icon: "hourglass" },
  terminado: { label: "Terminado", variant: "default", icon: "check" },
};

// a CPU do palco: personagem, relógio, o que ela está fazendo e a fila de prontos
export function CpuStage({ snap, misses, total }: { snap: Snapshot; misses: number; total: number }) {
  const indexOf = (id: string | null) => snap.processes.findIndex((p) => p.id === id);
  const running = snap.processes.find((p) => p.id === snap.running);

  let mood: CpuMood;
  let label: string;
  let detail: string;
  if (snap.cpu === "execucao") {
    mood = snap.late ? "atrasada" : "executando";
    label = `Executando ${snap.running}`;
    detail = snap.late
      ? "Já passou do deadline: o trecho fica cinza."
      : running
        ? `${running.executed} de ${running.executed + running.remaining} u.t. feitas.`
        : "";
  } else if (snap.cpu === "sobrecarga") {
    mood = "trocando";
    label = "Trocando de contexto";
    detail = `Sobrecarga antes de ${snap.running} entrar.`;
  } else if (snap.cpu === "ociosa") {
    mood = "ociosa";
    label = "Ociosa";
    detail = "Ninguém pronto. A CPU cochila.";
  } else {
    mood = misses ? "fim-atraso" : "fim";
    label = "Fim!";
    detail = misses ? `${misses} de ${total} deadlines estouraram.` : "Todos os deadlines cumpridos.";
  }

  return (
    <div className="cpu-box">
      <CpuCharacter mood={mood} />
      <div className="cpu-text">
        <div className="cpu-clock">
          t =<b>{snap.t}</b>
        </div>
        <div className="cpu-label">{label}</div>
        <div className="cpu-detail">{detail}</div>
      </div>
      <div className="queue-lane">
        <span className="queue-title">Fila de prontos</span>
        {snap.ready.length === 0 ? (
          <span className="queue-empty">vazia</span>
        ) : (
          <ol className="queue" aria-label="Fila de prontos, na ordem de escolha">
            {snap.ready.map((id) => (
              <li key={id} className="queue-token">
                <ProcessChip id={id} index={indexOf(id)} />
              </li>
            ))}
          </ol>
        )}
      </div>
    </div>
  );
}

const SAY: Partial<Record<EventType, (p: string) => string>> = {
  CHEGADA: (p) => `${p} chegou`,
  DESPACHO: (p) => `${p} recebeu a CPU`,
  PREEMPCAO: (p) => `${p} foi interrompido`,
  TERMINO: (p) => `${p} terminou`,
  ESTOURO: (p) => `${p} estourou o deadline`,
  PAGE_FAULT: (p) => `${p} sofreu page fault`,
  PAGINA_OK: (p) => `a página de ${p} chegou`,
  OCIOSA: () => "a CPU ficou ociosa",
};

// uma linha em português sobre o que acontece no instante atual
export function StepCaption({ snap }: { snap: Snapshot }) {
  const now = snap.events.filter((e) => e.t === snap.t);
  let text: string;
  if (now.length > 0) {
    const parts = now.map((e) => (SAY[e.tipo] ?? (() => e.tipo.toLowerCase()))(e.processo ?? ""));
    text = parts.join(" · ");
    text = text.charAt(0).toUpperCase() + text.slice(1) + ".";
  } else if (snap.cpu === "sobrecarga") {
    text = "Sobrecarga de contexto em andamento.";
  } else if (snap.cpu === "execucao") {
    text = `${snap.running} continua executando.`;
  } else if (snap.cpu === "ociosa") {
    text = "Nada acontece neste instante.";
  } else {
    text = "Simulação concluída.";
  }
  return (
    <p className="step-caption" aria-live="polite">
      <span className="step-t">t={snap.t}</span>
      <span>{text}</span>
    </p>
  );
}

export function CpuStatus({ snap }: { snap: Snapshot }) {
  return (
    <Card icon="work_queue" title="Processos agora" description={`Estado de cada processo em t = ${snap.t}.`}>
      <ul className="proc-status">
        {snap.processes.map((p, i) => {
          const st = STATUS[p.status];
          const total = p.executed + p.remaining;
          return (
            <li key={p.id} className={`status-${p.status}`}>
              <ProcessChip id={p.id} index={i} />
              <Badge variant={st.variant} icon={st.icon}>
                {st.label}
              </Badge>
              <ProgressBar value={(100 * p.executed) / total} color={processColorVar(i)} label={`${p.executed} de ${total} u.t. executadas`} />
              <span className="proc-progress-text">
                {p.executed}/{total}
              </span>
            </li>
          );
        })}
      </ul>
    </Card>
  );
}

const EVENT_BADGE: Record<EventType, { label: string; variant: BadgeVariant }> = {
  CHEGADA: { label: "Chegada", variant: "lightest" },
  DESPACHO: { label: "Despacho", variant: "success" },
  PREEMPCAO: { label: "Preempção", variant: "warning" },
  TERMINO: { label: "Término", variant: "default" },
  ESTOURO: { label: "Estouro", variant: "default" },
  PAGE_FAULT: { label: "Page fault", variant: "warning" },
  PAGINA_OK: { label: "Página carregada", variant: "info" },
  OCIOSA: { label: "CPU ociosa", variant: "lightest" },
};

export function EventLog({ snap }: { snap: Snapshot }) {
  const indexOf = (id: string) => snap.processes.findIndex((p) => p.id === id);
  const listRef = useRef<HTMLOListElement>(null);
  useEffect(() => {
    const el = listRef.current;
    if (el) {
      el.scrollTop = el.scrollHeight;
    }
  }, [snap.events.length]);

  return (
    <Card icon="event" title="Eventos" description="O que o motor decidiu, em ordem." flush>
      <ol className="event-log" ref={listRef}>
        {snap.events.map((e, i) => {
          const b = EVENT_BADGE[e.tipo];
          return (
            <li key={i} className="event-in">
              <span className="event-t">t={e.t}</span>
              <Badge variant={b.variant}>{b.label}</Badge>
              {e.processo && <ProcessChip id={e.processo} index={indexOf(e.processo)} size="sm" />}
              <span className="event-detail">
                {e.detalhe}
                {e.fila.length > 0 && <span className="event-queue"> fila [{e.fila.join(", ")}]</span>}
              </span>
            </li>
          );
        })}
      </ol>
    </Card>
  );
}

function fmt(v: number, digits = 2) {
  return v.toLocaleString("pt-BR", { minimumFractionDigits: digits, maximumFractionDigits: digits });
}

export function SummaryTiles({ result }: { result: SimResult }) {
  const r = result.resumo;
  const n = result.processos.length;
  const pct = (v: number) => `${fmt(v, 1)}%`;
  const int = (v: number) => String(Math.round(v));
  const tiles: Array<{ label: string; value: number; format: (v: number) => string; unit: string; icon: string; danger?: boolean }> = [
    { label: "Espera média", value: r.espera_media, format: (v) => fmt(v), unit: "u.t.", icon: "hourglass" },
    { label: "Turnaround médio", value: r.turnaround_medio, format: (v) => fmt(v), unit: "u.t.", icon: "rotate" },
    { label: "Resposta média", value: r.resposta_media, format: (v) => fmt(v), unit: "u.t.", icon: "clock" },
    { label: "Throughput", value: r.throughput, format: (v) => fmt(v, 3), unit: "processos por u.t.", icon: "metrics" },
    {
      label: "CPU ociosa",
      value: r.ociosa_pct,
      format: pct,
      unit: `${fmt(r.ociosa_sem_processo_pct, 1)}% sem processo + ${fmt(r.sobrecarga_pct, 1)}% sobrecarga`,
      icon: "pause",
    },
    { label: "Trocas de contexto", value: r.trocas_de_contexto, format: int, unit: `${r.preempcoes} preempções`, icon: "sync" },
    {
      label: "Deadlines perdidos",
      value: r.deadlines_perdidos,
      format: (v) => `${Math.round(v)} de ${n}`,
      unit: r.deadlines_perdidos === 0 ? "todos cumpridos" : "execução em cinza no Gantt",
      icon: r.deadlines_perdidos === 0 ? "success" : "warning",
      danger: r.deadlines_perdidos > 0,
    },
    { label: "Tempo total", value: r.tempo_total, format: int, unit: "u.t.", icon: "dayview" },
  ];
  if (result.configuracao.memoria_virtual) {
    tiles.push({
      label: "Page faults",
      value: r.page_faults,
      format: int,
      unit: `${result.configuracao.molduras} molduras ${result.configuracao.substituicao}`,
      icon: "offline",
    });
  }

  return (
    <div className="stat-grid">
      {tiles.map((t, i) => (
        <div key={t.label} className="stat-tile" style={{ animationDelay: `${i * 40}ms` }}>
          <span className={`stat-icon ${t.danger ? "danger" : ""}`}>
            <Icon name={t.icon} size="x-small" />
          </span>
          <span className="stat-text">
            <span className={`stat-value ${t.danger ? "danger" : ""}`}>
              <CountUp value={t.value} format={t.format} />
            </span>
            <span className="stat-label">{t.label}</span>
            {t.unit && <span className="stat-unit">{t.unit}</span>}
          </span>
        </div>
      ))}
    </div>
  );
}

export function ResultsTable({ result }: { result: SimResult }) {
  const vm = result.configuracao.memoria_virtual;
  const r = result.resumo;
  return (
    <Card icon="report" title="Tabela final" description="Turnaround = término − chegada · espera = turnaround − execução." flush>
      <div className="sim-table-wrap">
        <table className="slds-table slds-table_cell-buffer slds-table_bordered slds-table_striped results">
          <thead>
            <tr className="slds-line-height_reset">
              <th scope="col">ID</th>
              <th scope="col" className="num">Chegada</th>
              <th scope="col" className="num">Execução</th>
              <th scope="col" className="num">Deadline</th>
              <th scope="col" className="num">Prioridade</th>
              <th scope="col" className="num">Início(s)</th>
              <th scope="col" className="num">Término</th>
              <th scope="col" className="num">Espera</th>
              <th scope="col" className="num">Turnaround</th>
              <th scope="col" className="num">Resposta</th>
              {vm && <th scope="col" className="num">Page faults</th>}
              {vm && <th scope="col" className="num">Bloqueado</th>}
              <th scope="col">Deadline OK?</th>
            </tr>
          </thead>
          <tbody>
            {result.processos.map((p, i) => (
              <tr key={p.id}>
                <th scope="row">
                  <ProcessChip id={p.id} index={i} />
                </th>
                <td className="num">{p.chegada}</td>
                <td className="num">{p.execucao}</td>
                <td className="num">{p.deadline}</td>
                <td className="num">{p.prioridade}</td>
                <td className="num">{p.inicios.join(", ")}</td>
                <td className="num">{p.termino}</td>
                <td className="num">{p.espera}</td>
                <td className="num">{p.turnaround}</td>
                <td className="num">{p.resposta}</td>
                {vm && <td className="num">{p.page_faults}</td>}
                {vm && <td className="num">{p.tempo_bloqueado}</td>}
                <td>
                  {p.deadline_ok ? (
                    <Badge variant="success" icon="success">
                      Sim
                    </Badge>
                  ) : (
                    <Badge variant="default" icon="warning">
                      Estourou
                    </Badge>
                  )}
                </td>
              </tr>
            ))}
          </tbody>
          <tfoot>
            <tr>
              <th scope="row">Média</th>
              <td colSpan={6} />
              <td className="num strong">{fmt(r.espera_media)}</td>
              <td className="num strong">{fmt(r.turnaround_medio)}</td>
              <td className="num strong">{fmt(r.resposta_media)}</td>
              {vm && <td className="num strong">{r.page_faults}</td>}
              {vm && <td />}
              <td className="strong">
                {result.processos.length - r.deadlines_perdidos}/{result.processos.length}
              </td>
            </tr>
          </tfoot>
        </table>
      </div>
    </Card>
  );
}
