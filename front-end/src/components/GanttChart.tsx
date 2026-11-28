import { useEffect, useLayoutEffect, useRef, useState, type MouseEvent, type ReactNode } from "react";
import { processColorVar } from "../lib/colors";
import type { Segment, SimResult } from "../lib/types";

const LABEL_W = 104;
const ROW_H = 28;
const ROW_GAP = 10;
const TOP = 12;
const CPU_GAP = 14;
const AXIS_H = 28;

interface Tooltip {
  x: number;
  y: number;
  title: string;
  lines: string[];
}

const KIND_LABEL: Record<Segment["tipo"], string> = {
  execucao: "Execução",
  sobrecarga: "Sobrecarga de contexto",
  ociosa: "CPU ociosa",
  disco: "Aguardando disco",
};

function segmentTooltip(s: Segment): Omit<Tooltip, "x" | "y"> {
  const len = s.fim - s.inicio;
  const title = s.tipo === "execucao" && s.estouro ? "Execução após o deadline" : KIND_LABEL[s.tipo];
  const who =
    s.tipo === "sobrecarga" ? `carregando ${s.processo}` : s.tipo === "ociosa" ? "nenhum processo pronto" : s.processo!;
  return { title, lines: [who, `[${s.inicio}, ${s.fim}) · ${len} u.t.`] };
}

// trechos entre a chegada e o término em que o processo não executa, não carrega
// contexto e não espera o disco: está na fila de prontos
function waitingIntervals(r: SimResult, id: string, from: number, to: number): Array<[number, number]> {
  const busy = [...r.gantt, ...r.bloqueios]
    .filter((s) => s.processo === id && s.tipo !== "ociosa")
    .map((s) => [s.inicio, s.fim] as [number, number])
    .sort((a, b) => a[0] - b[0]);
  const out: Array<[number, number]> = [];
  let t = from;
  for (const [a, b] of busy) {
    if (a > t) {
      out.push([t, Math.min(a, to)]);
    }
    t = Math.max(t, b);
  }
  if (t < to) {
    out.push([t, to]);
  }
  return out.filter(([a, b]) => b > a);
}

// verde = execução, vermelho = sobrecarga, cinza = depois do deadline, tracejado = deadline
export function GanttChart({
  result,
  cursor,
  onSeek,
}: {
  result: SimResult;
  cursor: number;
  onSeek: (t: number) => void;
}) {
  const wrapRef = useRef<HTMLDivElement>(null);
  const [width, setWidth] = useState(800);
  const [tip, setTip] = useState<Tooltip | null>(null);

  useLayoutEffect(() => {
    const el = wrapRef.current;
    if (!el) {
      return;
    }
    const ro = new ResizeObserver(() => setWidth(el.clientWidth));
    ro.observe(el);
    setWidth(el.clientWidth);
    return () => ro.disconnect();
  }, []);

  const makespan = Math.max(1, result.resumo.tempo_total);
  let axisEnd = makespan;
  for (const p of result.processos) {
    if (p.deadline > axisEnd && p.deadline <= 2 * makespan) {
      axisEnd = p.deadline;
    }
  }
  const unit = Math.max(22, Math.min(48, (width - LABEL_W - 24) / axisEnd));
  const chartW = LABEL_W + axisEnd * unit + 24;
  const n = result.processos.length;
  const cpuY = TOP + n * (ROW_H + ROW_GAP) + CPU_GAP;
  const chartH = cpuY + ROW_H + AXIS_H;
  const x = (t: number) => LABEL_W + t * unit;
  const rowY = (i: number) => TOP + i * (ROW_H + ROW_GAP);
  const indexOf = new Map(result.processos.map((p, i) => [p.id, i]));

  // mantém o cursor visível durante a reprodução
  useEffect(() => {
    const el = wrapRef.current;
    if (!el) {
      return;
    }
    const px = x(cursor);
    if (px < el.scrollLeft + LABEL_W || px > el.scrollLeft + el.clientWidth - 40) {
      el.scrollTo({ left: Math.max(0, px - el.clientWidth / 2), behavior: "smooth" });
    }
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [cursor, unit]);

  const showTip = (e: MouseEvent, s: Segment) => {
    const box = wrapRef.current!.getBoundingClientRect();
    setTip({ x: e.clientX - box.left + wrapRef.current!.scrollLeft, y: e.clientY - box.top, ...segmentTooltip(s) });
  };

  // desenha a parte já revelada com cor cheia e o futuro esmaecido.
  // Ao montar, cada trecho "cresce" da esquerda, em ordem de tempo.
  const bar = (s: Segment, y: number, h: number, cls: string, key: string, label?: string): ReactNode => {
    const x0 = x(s.inicio);
    const w = (s.fim - s.inicio) * unit;
    const frac = Math.max(0, Math.min(1, (cursor - s.inicio) / (s.fim - s.inicio)));
    const fitsLabel = label && label.length * 7.2 + 8 <= w;
    return (
      <g
        key={key}
        className="g-seg grow"
        style={{ animationDelay: `${Math.min(900, s.inicio * 28)}ms` }}
        onMouseMove={(e) => showTip(e, s)}
        onMouseLeave={() => setTip(null)}
      >
        <rect x={x0 + 1} y={y} width={Math.max(0, w - 2)} height={h} rx={3} className={`${cls} future`} />
        <rect
          x={x0 + 1}
          y={y}
          width={Math.max(0, w - 2)}
          height={h}
          rx={3}
          className={`${cls} reveal`}
          style={{ transform: `scaleX(${frac})` }}
        />
        {cls === "g-overhead" && (
          <rect
            x={x0 + 1}
            y={y}
            width={Math.max(0, w - 2)}
            height={h}
            rx={3}
            className={`g-ovh-hatch ${frac < 1 ? "future" : ""}`}
          />
        )}
        {fitsLabel && frac >= 1 && (
          <text x={x0 + w / 2} y={y + h / 2} className={`g-seg-label ${cls === "g-late" ? "late" : ""}`}>
            {label}
          </text>
        )}
      </g>
    );
  };

  const ticks: number[] = [];
  const step = unit >= 30 ? 1 : unit >= 22 ? 2 : 5;
  for (let t = 0; t <= axisEnd; t += step) {
    ticks.push(t);
  }
  if (ticks[ticks.length - 1] !== axisEnd) {
    ticks.push(axisEnd);
  }

  return (
    <div className="gantt-wrap" ref={wrapRef}>
      <svg
        width={chartW}
        height={chartH}
        className="gantt"
        role="img"
        aria-label={`Gráfico de Gantt do ${result.algoritmo}`}
        onClick={(e) => {
          const box = (e.currentTarget as SVGSVGElement).getBoundingClientRect();
          const t = Math.round((e.clientX - box.left - LABEL_W) / unit);
          if (t >= 0) {
            onSeek(Math.min(makespan, t));
          }
        }}
      >
        <defs>
          {/* sobrecarga: listras sobre o vermelho, para não depender só da cor */}
          <pattern id="g-ovh" width="5" height="5" patternUnits="userSpaceOnUse" patternTransform="rotate(45)">
            <line x1="0" y1="0" x2="0" y2="5" className="g-ovh-stripe" />
          </pattern>
          <pattern id="g-hatch" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(45)">
            <rect width="6" height="6" className="g-disk-bg" />
            <line x1="0" y1="0" x2="0" y2="6" className="g-disk-line" />
          </pattern>
        </defs>

        {/* grade */}
        {Array.from({ length: axisEnd + 1 }, (_, t) => (
          <line key={t} x1={x(t)} x2={x(t)} y1={TOP - 6} y2={cpuY + ROW_H + 4} className="g-grid" />
        ))}
        {ticks.map((t) => (
          <text key={t} x={x(t)} y={cpuY + ROW_H + 18} className="g-axis">
            {t}
          </text>
        ))}

        {/* linhas dos processos */}
        {result.processos.map((p, i) => (
          <g key={p.id}>
            <rect x={LABEL_W} y={rowY(i)} width={axisEnd * unit} height={ROW_H} className="g-track" />
            <circle cx={5} cy={rowY(i) + ROW_H / 2} r={5} style={{ fill: processColorVar(i) }} />
            <text x={16} y={rowY(i) + ROW_H / 2} className="g-row-label">
              {p.id}
            </text>
            <text x={LABEL_W - 10} y={rowY(i) + ROW_H / 2} className="g-row-meta">
              p{p.prioridade} · d{p.deadline}
            </text>
            {/* espera: tracejado vazio enquanto o processo está pronto, mas fora da CPU */}
            {waitingIntervals(result, p.id, p.chegada, p.termino).map(([a, b]) => {
              const end = Math.min(b, cursor);
              return end > a ? (
                <rect
                  key={`w${a}`}
                  x={x(a) + 1}
                  y={rowY(i) + 9}
                  width={Math.max(0, (end - a) * unit - 2)}
                  height={ROW_H - 18}
                  rx={3}
                  className="g-wait"
                >
                  <title>{`${p.id} esperando [${a}, ${b})`}</title>
                </rect>
              ) : null;
            })}
            {/* chegada */}
            <circle cx={x(p.chegada)} cy={rowY(i) + ROW_H / 2} r={4} className="g-arrival">
              <title>{`${p.id} chega em t=${p.chegada}`}</title>
            </circle>
          </g>
        ))}

        {result.gantt.map((s, k) => {
          const i = s.processo !== null ? indexOf.get(s.processo) : undefined;
          if (i === undefined || s.tipo === "ociosa") {
            return null;
          }
          const cls = s.tipo === "sobrecarga" ? "g-overhead" : s.estouro ? "g-late" : "g-run";
          return bar(s, rowY(i) + 4, ROW_H - 8, cls, `p${k}`);
        })}

        {result.bloqueios.map((s, k) => bar(s, rowY(indexOf.get(s.processo!)!) + 4, ROW_H - 8, "g-disk", `b${k}`))}

        {result.eventos
          .filter((e) => e.tipo === "PAGE_FAULT" && e.processo !== null)
          .map((e, k) => (
            <path
              key={`f${k}`}
              d={`M${x(e.t) - 5} ${rowY(indexOf.get(e.processo!)!) - 6} h10 l-5 7 z`}
              className={`g-fault ${e.t >= cursor ? "future" : ""}`}
            >
              <title>{`page fault de ${e.processo} em t=${e.t}: ${e.detalhe}`}</title>
            </path>
          ))}

        {/* deadline absoluto */}
        {result.processos.map((p, i) =>
          p.deadline <= axisEnd ? (
            <line
              key={`d${p.id}`}
              x1={x(p.deadline)}
              x2={x(p.deadline)}
              y1={rowY(i) - 4}
              y2={rowY(i) + ROW_H + 4}
              className={`g-deadline ${p.deadline_ok ? "" : "missed"}`}
            >
              <title>{`deadline de ${p.id}: t=${p.deadline}${p.deadline_ok ? "" : " (estourado)"}`}</title>
            </line>
          ) : (
            <text key={`d${p.id}`} x={x(axisEnd) + 6} y={rowY(i) + ROW_H / 2} className="g-row-meta start">
              d{p.deadline} ›
            </text>
          ),
        )}

        {/* CPU */}
        <text x={0} y={cpuY + ROW_H / 2} className="g-row-label">
          CPU
        </text>
        {result.gantt.map((s, k) => {
          const cls =
            s.tipo === "ociosa" ? "g-idle" : s.tipo === "sobrecarga" ? "g-overhead" : s.estouro ? "g-late" : "g-run";
          return bar(s, cpuY, ROW_H, cls, `c${k}`, s.tipo === "execucao" ? s.processo! : undefined);
        })}

        {/* cursor */}
        <g className="g-cursor-g" style={{ transform: `translateX(${x(cursor)}px)` }}>
          <line x1={0} x2={0} y1={TOP - 10} y2={cpuY + ROW_H + 6} className="g-cursor" />
          <circle cx={0} cy={TOP - 10} r={4} className="g-cursor-dot" />
        </g>
      </svg>

      {tip && (
        <div className="slds-popover slds-popover_tooltip sim-tooltip" style={{ left: tip.x + 12, top: tip.y + 12 }} role="tooltip">
          <div className="slds-popover__body">
            <strong>{tip.title}</strong>
            {tip.lines.map((l) => (
              <span key={l}>{l}</span>
            ))}
          </div>
        </div>
      )}
    </div>
  );
}

export function GanttLegend({ vm }: { vm: boolean }) {
  return (
    <ul className="gantt-legend" aria-label="Legenda do Gantt">
      <li>
        <span className="swatch g-run" /> Execução
      </li>
      <li>
        <span className="swatch g-late" /> Estouro de deadline
      </li>
      <li>
        <span className="swatch g-overhead" /> Sobrecarga de contexto
      </li>
      <li>
        <span className="swatch g-idle" /> CPU ociosa
      </li>
      <li>
        <span className="swatch-line" /> Deadline
      </li>
      <li>
        <span className="swatch-wait" /> Esperando na fila
      </li>
      <li>
        <span className="swatch-arrival" /> Chegada
      </li>
      {vm && (
        <>
          <li>
            <span className="swatch g-disk-swatch" /> Aguardando disco
          </li>
          <li>
            <span className="swatch-fault" /> Page fault
          </li>
        </>
      )}
    </ul>
  );
}
