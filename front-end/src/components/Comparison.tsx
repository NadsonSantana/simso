import { useState } from "react";
import { algorithmByName } from "../lib/algorithms";
import type { SimResult, Summary } from "../lib/types";
import { Card, Icon } from "./slds";

function fmt(v: number, digits: number) {
  return v.toLocaleString("pt-BR", { minimumFractionDigits: digits, maximumFractionDigits: digits });
}

const LABEL_W = 132;
const ROW = 22;
const STRIP_H = 14;

// uma faixa de CPU por algoritmo, todas na mesma escala de tempo
function TimelineStrips({ results }: { results: SimResult[] }) {
  const max = Math.max(...results.map((r) => r.resumo.tempo_total), 1);
  const unit = 640 / max;
  const width = LABEL_W + max * unit + 8;
  const height = results.length * ROW + 24;
  const step = max <= 20 ? 2 : max <= 50 ? 5 : 10;

  return (
    <div className="gantt-wrap">
      <svg width={width} height={height} className="gantt strips" role="img" aria-label="Linha do tempo da CPU em cada algoritmo">
        <defs>
          <pattern id="s-ovh" width="5" height="5" patternUnits="userSpaceOnUse" patternTransform="rotate(45)">
            <line x1="0" y1="0" x2="0" y2="5" className="g-ovh-stripe" />
          </pattern>
        </defs>
        {Array.from({ length: Math.floor(max / step) + 1 }, (_, k) => k * step).map((t) => (
          <g key={t}>
            <line x1={LABEL_W + t * unit} x2={LABEL_W + t * unit} y1={0} y2={results.length * ROW} className="g-grid" />
            <text x={LABEL_W + t * unit} y={results.length * ROW + 14} className="g-axis">
              {t}
            </text>
          </g>
        ))}
        {results.map((r, i) => {
          const y = i * ROW + (ROW - STRIP_H) / 2;
          return (
            <g key={r.algoritmo}>
              <text x={0} y={y + STRIP_H / 2} className="g-row-label">
                {algorithmByName(r.algoritmo)?.title ?? r.algoritmo}
              </text>
              {r.gantt.map((s, k) => {
                const cls =
                  s.tipo === "ociosa" ? "g-idle" : s.tipo === "sobrecarga" ? "g-overhead" : s.estouro ? "g-late" : "g-run";
                const geo = {
                  x: LABEL_W + s.inicio * unit + 0.5,
                  y,
                  width: Math.max(0.5, (s.fim - s.inicio) * unit - 1),
                  height: STRIP_H,
                  rx: 2,
                };
                return (
                  <g key={k}>
                    <rect {...geo} className={cls}>
                      <title>{`${r.algoritmo}: ${s.tipo === "execucao" ? s.processo : s.tipo} [${s.inicio}, ${s.fim})`}</title>
                    </rect>
                    {cls === "g-overhead" && <rect {...geo} style={{ fill: "url(#s-ovh)" }} className="g-ovh-hatch-strip" />}
                  </g>
                );
              })}
            </g>
          );
        })}
      </svg>
    </div>
  );
}

interface Metric {
  key: keyof Summary;
  title: string;
  unit: string;
  digits: number;
}

const METRICS: Metric[] = [
  { key: "espera_media", title: "Espera média", unit: "u.t.", digits: 2 },
  { key: "turnaround_medio", title: "Turnaround médio", unit: "u.t.", digits: 2 },
  { key: "resposta_media", title: "Resposta média", unit: "u.t.", digits: 2 },
  { key: "ociosa_pct", title: "CPU ociosa", unit: "%", digits: 1 },
  { key: "trocas_de_contexto", title: "Trocas de contexto", unit: "", digits: 0 },
  { key: "deadlines_perdidos", title: "Deadlines perdidos", unit: "", digits: 0 },
];

const BAR_H = 16;
const BAR_ROW = 26;
const BAR_LABEL_W = 108;
const BAR_W = 220;
const VALUE_W = 56;

// barras horizontais de uma métrica (série única: menor é melhor em todas)
function MetricBars({ metric, results }: { metric: Metric; results: SimResult[] }) {
  const [hover, setHover] = useState<number | null>(null);
  const values = results.map((r) => r.resumo[metric.key]);
  const max = Math.max(...values, 0);
  const best = Math.min(...values);
  const scale = max > 0 ? BAR_W / max : 0;
  const height = results.length * BAR_ROW;

  return (
    <figure className="metric-chart">
      <figcaption>
        {metric.title}
        {metric.unit && <span className="text-subtle"> ({metric.unit})</span>}
      </figcaption>
      <svg width={BAR_LABEL_W + BAR_W + VALUE_W} height={height} role="img" aria-label={`${metric.title} por algoritmo`}>
        <defs>
          <linearGradient id={`bar-best-${metric.key}`} x1="0" x2="1" y1="0" y2="0">
            <stop offset="0%" className="bar-stop-start" />
            <stop offset="100%" className="bar-stop-end" />
          </linearGradient>
        </defs>
        <line x1={BAR_LABEL_W} x2={BAR_LABEL_W} y1={0} y2={height} className="g-baseline" />
        {results.map((r, i) => {
          const v = values[i];
          const w = v * scale;
          const y = i * BAR_ROW + (BAR_ROW - BAR_H) / 2;
          const rr = Math.min(4, w); // 4px arredondado só na ponta do dado
          const path =
            w > 0
              ? `M${BAR_LABEL_W} ${y} h${w - rr} a${rr} ${rr} 0 0 1 ${rr} ${rr} v${BAR_H - 2 * rr} a${rr} ${rr} 0 0 1 ${-rr} ${rr} h${-(w - rr)} z`
              : "";
          const isBest = v === best;
          return (
            <g
              key={r.algoritmo}
              onMouseEnter={() => setHover(i)}
              onMouseLeave={() => setHover(null)}
              className={hover !== null && hover !== i ? "dim" : ""}
            >
              <rect x={0} y={i * BAR_ROW} width={BAR_LABEL_W + BAR_W + VALUE_W} height={BAR_ROW} className="hit" />
              <text x={BAR_LABEL_W - 8} y={y + BAR_H / 2} className={`bar-label ${isBest ? "best" : ""}`}>
                {algorithmByName(r.algoritmo)?.title ?? r.algoritmo}
              </text>
              {path && (
                <path d={path} className="bar" style={isBest ? { fill: `url(#bar-best-${metric.key})` } : undefined} />
              )}
              <text x={BAR_LABEL_W + w + 6} y={y + BAR_H / 2} className={`bar-value ${isBest ? "best" : ""}`}>
                {fmt(v, metric.digits)}
              </text>
            </g>
          );
        })}
      </svg>
      {hover !== null && (
        <p className="metric-hover" role="status">
          <strong>{algorithmByName(results[hover].algoritmo)?.title}</strong>: {fmt(values[hover], metric.digits)}
          {metric.unit && ` ${metric.unit}`}
          {values[hover] === best ? " · melhor valor" : ` · ${fmt(values[hover] - best, metric.digits)} acima do melhor`}
        </p>
      )}
    </figure>
  );
}

export function Comparison({ results }: { results: SimResult[] }) {
  const vm = results[0]?.configuracao.memoria_virtual ?? false;
  const n = results[0]?.processos.length ?? 0;

  return (
    <div className="stack">
      <Card icon="timeslot" title="Linha do tempo da CPU" description="Mesma escala de tempo para todos os algoritmos.">
        <TimelineStrips results={results} />
        <ul className="gantt-legend compact">
          <li>
            <span className="swatch g-run" /> Execução
          </li>
          <li>
            <span className="swatch g-late" /> Estouro de deadline
          </li>
          <li>
            <span className="swatch g-overhead" /> Sobrecarga
          </li>
          <li>
            <span className="swatch g-idle" /> Ociosa
          </li>
        </ul>
      </Card>

      <Card icon="performance" title="Métricas" description="Em todas, menor é melhor. O melhor valor aparece em destaque.">
        <div className="metric-grid">
          {METRICS.map((m) => (
            <MetricBars key={m.key} metric={m} results={results} />
          ))}
        </div>
      </Card>

      <Card icon="report" title="Tabela comparativa" flush>
        <div className="sim-table-wrap">
          <table className="slds-table slds-table_cell-buffer slds-table_bordered slds-table_striped results">
            <thead>
              <tr className="slds-line-height_reset">
                <th>Algoritmo</th>
                <th className="num">Espera</th>
                <th className="num">Turnaround</th>
                <th className="num">Resposta</th>
                <th className="num">Throughput</th>
                <th className="num">Ociosa (%)</th>
                <th className="num">Trocas</th>
                <th className="num">Preempções</th>
                <th className="num">Deadlines perdidos</th>
                <th className="num">Tempo total</th>
                {vm && <th className="num">Page faults</th>}
              </tr>
            </thead>
            <tbody>
              {results.map((r) => {
                const s = r.resumo;
                return (
                  <tr key={r.algoritmo}>
                    <td className="strong">{algorithmByName(r.algoritmo)?.title ?? r.algoritmo}</td>
                    <td className="num">{fmt(s.espera_media, 2)}</td>
                    <td className="num">{fmt(s.turnaround_medio, 2)}</td>
                    <td className="num">{fmt(s.resposta_media, 2)}</td>
                    <td className="num">{fmt(s.throughput, 3)}</td>
                    <td className="num">{fmt(s.ociosa_pct, 1)}</td>
                    <td className="num">{s.trocas_de_contexto}</td>
                    <td className="num">{s.preempcoes}</td>
                    <td className="num">
                      {s.deadlines_perdidos > 0 && <Icon name="warning" size="xx-small" className="text-danger" />} {s.deadlines_perdidos}/{n}
                    </td>
                    <td className="num">{s.tempo_total}</td>
                    {vm && <td className="num">{s.page_faults}</td>}
                  </tr>
                );
              })}
            </tbody>
          </table>
        </div>
      </Card>
    </div>
  );
}
