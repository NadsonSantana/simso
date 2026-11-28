import { useEffect, useState } from "react";
import { ALGORITHMS, type AlgorithmId } from "../lib/algorithms";
import { simulate } from "../lib/api";
import { processColorVar } from "../lib/colors";
import { PRESETS } from "../lib/presets";
import type { SimResult } from "../lib/types";

// personalidade de cada algoritmo, em uma frase
const PERSONA: Record<AlgorithmId, { motto: string; watch: string }> = {
  fifo: { motto: "Quem chega primeiro, usa primeiro.", watch: "Efeito comboio: um longo na frente atrasa todos." },
  sjf: { motto: "O mais curto fura a fila.", watch: "Menor espera média, mas não olha prazos." },
  rr: { motto: "Cada um tem a sua vez.", watch: "Melhor resposta, mas cada quantum custa uma troca." },
  prio: { motto: "VIP passa direto.", watch: "Sem envelhecimento: os de baixo podem esperar muito." },
  edf: { motto: "O prazo mais perto manda.", watch: "Ótimo sem sobrecarga, mas ignora o custo da troca." },
  cfs: { motto: "Justiça medida em vruntime.", watch: "Muito justo, muito trocado: fatia 1 vira sobrecarga." },
  fuzzy: { motto: "Pesa tudo antes de decidir.", watch: "Brilha quando prazos, prioridades e trocas brigam." },
};

function fmt(v: number) {
  return v.toLocaleString("pt-BR", { minimumFractionDigits: 2, maximumFractionDigits: 2 });
}

function MiniGantt({ result, span }: { result: SimResult; span: number }) {
  const index = new Map(result.processos.map((p, i) => [p.id, i]));
  return (
    <div className="mini-gantt" aria-hidden="true">
      {result.gantt.map((s, k) => {
        const cls = s.tipo === "sobrecarga" ? "ovh" : s.tipo === "ociosa" ? "idle" : s.estouro ? "late" : "";
        const color = cls === "" && s.processo ? processColorVar(index.get(s.processo) ?? -1) : undefined;
        return <span key={k} className={cls} style={{ width: `${((s.fim - s.inicio) / span) * 100}%`, background: color }} />;
      })}
    </div>
  );
}

// cartas viráveis: frente com o lema e o Gantt do caso base, verso com a regra e os números
export function Cast() {
  const [results, setResults] = useState<SimResult[] | null>(null);
  const [flipped, setFlipped] = useState<Set<AlgorithmId>>(new Set());

  useEffect(() => {
    let cancelled = false;
    simulate(PRESETS[0].input, "all")
      .then((r) => !cancelled && setResults(r))
      .catch(() => !cancelled && setResults([]));
    return () => {
      cancelled = true;
    };
  }, []);

  const span = results?.length ? Math.max(...results.map((r) => r.resumo.tempo_total)) : 1;

  return (
    <div className="cast">
      {ALGORITHMS.map((a) => {
        const r = results?.find((x) => x.algoritmo === a.name);
        const on = flipped.has(a.id);
        const tag = a.id === "fuzzy" ? "autoral" : a.preemptive ? "preemptivo" : "não preemptivo";
        return (
          <button
            key={a.id}
            type="button"
            className="cast-card"
            aria-pressed={on}
            aria-label={`${a.title}: ${on ? "mostrar a frente" : "virar a carta"}`}
            onClick={() =>
              setFlipped((s) => {
                const n = new Set(s);
                if (n.has(a.id)) {
                  n.delete(a.id);
                } else {
                  n.add(a.id);
                }
                return n;
              })
            }
          >
            <span className="cast-inner">
              <span className="cast-face">
                <span className="cast-tag-row">
                  <span className={`tag ${a.id === "fuzzy" ? "tag-own" : a.preemptive ? "tag-pre" : ""}`}>{tag}</span>
                  {r && <span className="cast-total">{r.resumo.tempo_total} u.t.</span>}
                </span>
                <span className="cast-name">{a.title}</span>
                {r ? <MiniGantt result={r} span={span} /> : <span className="mini-gantt" />}
                <span className="cast-motto">{PERSONA[a.id].motto}</span>
                <span className="cast-hint">Clique para virar</span>
              </span>
              <span className="cast-face cast-back">
                <span className="cast-name small">{a.title}</span>
                <span className="cast-how">{a.summary}</span>
                {r && (
                  <span className="cast-stats">
                    <span>Espera média</span>
                    <b>{fmt(r.resumo.espera_media)}</b>
                    <span>Resposta média</span>
                    <b>{fmt(r.resumo.resposta_media)}</b>
                    <span>Trocas · preempções</span>
                    <b>
                      {r.resumo.trocas_de_contexto} · {r.resumo.preempcoes}
                    </b>
                    <span>Deadlines perdidos</span>
                    <b>
                      {r.resumo.deadlines_perdidos} de {r.processos.length}
                    </b>
                  </span>
                )}
                <span className="cast-watch">{PERSONA[a.id].watch}</span>
              </span>
            </span>
          </button>
        );
      })}
    </div>
  );
}

// o laço do motor como uma roda: uma estação por passo, clique para ler
const STEPS = [
  { h: "Admitir", t: "Chegadas e quem voltou do disco entram na fila de prontos.", api: ["on_arrival", "on_ready"] },
  { h: "Preempção?", t: "Se o algoritmo é preemptivo, ele diz se quem está na CPU deve sair agora. Quem sai volta para a fila.", api: ["should_preempt"] },
  { h: "Escolher", t: "Com a CPU livre, o algoritmo devolve o próximo. Se ninguém está pronto, a CPU fica ociosa e o relógio anda.", api: ["pick_next"] },
  { h: "Trocar", t: "Se o escolhido é diferente do anterior, conta uma troca de contexto e cobra a sobrecarga (trecho listrado).", api: ["on_dispatch"] },
  { h: "Página?", t: "Com memória virtual, a página desta unidade precisa estar carregada. Se não está: page fault, o processo bloqueia e o laço recomeça no mesmo instante.", api: ["memory.cc"] },
  { h: "Executar", t: "Uma unidade de tempo de CPU. Se o relógio já passou do deadline, o trecho fica cinza.", api: ["on_tick"] },
  { h: "Terminou?", t: "Registra o término, avisa se estourou o deadline e libera as molduras. Próxima volta.", api: ["metrics.cc"] },
];

export function EngineLoop() {
  const [step, setStep] = useState(0);
  const [auto, setAuto] = useState(true);

  useEffect(() => {
    if (!auto || window.matchMedia("(prefers-reduced-motion: reduce)").matches) {
      return;
    }
    const id = setInterval(() => setStep((s) => (s + 1) % STEPS.length), 2600);
    return () => clearInterval(id);
  }, [auto]);

  const n = STEPS.length;
  const pos = (i: number, r: number) => {
    const a = -Math.PI / 2 + (i * 2 * Math.PI) / n;
    return [200 + r * Math.cos(a), 200 + r * Math.sin(a)];
  };
  const [rx, ry] = pos(step, 118);
  const s = STEPS[step];

  return (
    <div className="engine-loop">
      <svg viewBox="0 0 400 400" className="ring" role="group" aria-label="Laço do motor">
        <circle className="ring-path" cx="200" cy="200" r="150" />
        <text x="200" y="190" className="ring-center">
          1 u.t.
        </text>
        <text x="200" y="214" className="ring-sub">
          por volta
        </text>
        <circle className="ring-runner" r="7" cx={rx} cy={ry} />
        {STEPS.map((st, i) => {
          const [x, y] = pos(i, 150);
          const go = () => {
            setAuto(false);
            setStep(i);
          };
          return (
            <g
              key={st.h}
              className={`station ${i === step ? "on" : ""}`}
              tabIndex={0}
              role="button"
              aria-label={`${i + 1}. ${st.h}`}
              aria-pressed={i === step}
              onClick={go}
              onKeyDown={(e) => {
                if (e.key === "Enter" || e.key === " ") {
                  e.preventDefault();
                  go();
                }
              }}
            >
              <circle cx={x} cy={y} r="26" />
              <text x={x} y={y}>
                {i + 1}
              </text>
            </g>
          );
        })}
      </svg>
      <div className="loop-card" aria-live="polite">
        <span className="sim-eyebrow">
          Estação {step + 1} de {n}
        </span>
        <h3>{s.h}</h3>
        <p>{s.t}</p>
        <div className="loop-api">
          {s.api.map((a) => (
            <code key={a}>{a}</code>
          ))}
        </div>
      </div>
    </div>
  );
}
