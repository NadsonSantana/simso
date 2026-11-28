import { useState } from "react";

// mesmas funções de pertinência e regras de back-end/schedulers/fuzzy.cc
const rampDown = (x: number, a: number, b: number) => (x <= a ? 1 : x >= b ? 0 : (b - x) / (b - a));
const rampUp = (x: number, a: number, b: number) => 1 - rampDown(x, a, b);
const tri = (x: number, a: number, b: number, c: number) =>
  x <= a || x >= c ? 0 : x <= b ? (x - a) / (b - a) : (c - x) / (c - b);

function urgency(s: number, r: number, pr: number, w: number) {
  const lost = s < 0;
  const critica = lost ? 0 : rampDown(s, 0, 1);
  const proxima = lost ? 0 : tri(s, 0, 1.5, 3);
  const folgada = rampUp(s, 2, 4);
  const curto = rampDown(r, 0.2, 0.5);
  const medio = tri(r, 0.2, 0.5, 0.8);
  const longo = rampUp(r, 0.5, 0.8);
  const alta = rampDown(pr, 0, 0.5);
  const media = tri(pr, 0, 0.5, 1);
  const baixa = rampUp(pr, 0.5, 1);
  const espera = rampUp(w, 1, 3);
  const rules: Array<[string, number, number]> = [
    ["folga crítica", critica, 1.0],
    ["folga próxima e restante curto", Math.min(proxima, curto), 0.85],
    ["prioridade alta e restante curto", Math.min(alta, curto), 0.75],
    ["folga próxima", proxima, 0.7],
    ["espera longa (envelhecimento)", espera, 0.65],
    ["prioridade alta", alta, 0.6],
    ["restante curto", curto, 0.55],
    ["prioridade média", media, 0.45],
    ["restante médio", medio, 0.4],
    ["deadline perdido", lost ? 1 : 0, 0.3],
    ["folga folgada", folgada, 0.25],
    ["folgada e prioridade baixa", Math.min(folgada, baixa), 0.2],
    ["restante longo e prioridade baixa", Math.min(longo, baixa), 0.15],
  ];
  let num = 0;
  let den = 0;
  for (const [, weight, out] of rules) {
    num += weight * out;
    den += weight;
  }
  return { u: den > 0 ? num / den : 0.5, rules };
}

const fmt = (v: number, d = 2) => v.toLocaleString("pt-BR", { minimumFractionDigits: d, maximumFractionDigits: d });

const PRESETS: Array<{ label: string; v: [number, number, number, number] }> = [
  { label: "Prazo estourado", v: [-0.2, 0.5, 0.5, 0.5] },
  { label: "Prazo apertado", v: [0.3, 0.6, 0.5, 0] },
  { label: "Longo e sem pressa", v: [4.5, 0.9, 1, 0] },
  { label: "Esquecido na fila", v: [4, 0.6, 1, 3.5] },
];

export function FuzzyLab() {
  const [[s, r, pr, w], setV] = useState<[number, number, number, number]>([0.8, 0.3, 0.5, 0.5]);
  const { u, rules } = urgency(s, r, pr, w);
  const set = (i: number, value: number) =>
    setV((old) => old.map((x, k) => (k === i ? value : x)) as [number, number, number, number]);
  const ang = ((-90 + u * 180) * Math.PI) / 180;
  const verdict =
    u >= 0.8
      ? "Urgentíssimo: vai para a frente."
      : u >= 0.6
        ? "Urgente: forte candidato à CPU."
        : u >= 0.4
          ? "Neutro: depende de quem mais está na fila."
          : "Pode esperar: cede a vez.";

  const sliders = [
    { id: "lab-folga", label: "Folga até o deadline", min: -1, max: 5, step: 0.1, value: s, out: s < 0 ? "perdida" : `${fmt(s, 1)}×`, ends: ["já perdeu", "muita folga"] },
    { id: "lab-rest", label: "Tempo restante", min: 0, max: 1, step: 0.01, value: r, out: `${Math.round(r * 100)}%`, ends: ["quase acabando", "o mais longo"] },
    { id: "lab-prio", label: "Prioridade", min: 0, max: 1, step: 0.01, value: pr, out: pr < 0.25 ? "alta" : pr < 0.75 ? "média" : "baixa", ends: ["a mais alta", "a mais baixa"] },
    { id: "lab-esp", label: "Tempo na fila", min: 0, max: 4, step: 0.1, value: w, out: `${fmt(w, 1)}×`, ends: ["acabou de entrar", "esquecido"] },
  ];

  return (
    <div className="fuzzy-lab">
      <div className="lab-panel">
        {sliders.map((sl, i) => (
          <div className="lab-slider" key={sl.id}>
            <label htmlFor={sl.id}>
              {sl.label} <output htmlFor={sl.id}>{sl.out}</output>
            </label>
            <input
              id={sl.id}
              type="range"
              min={sl.min}
              max={sl.max}
              step={sl.step}
              value={sl.value}
              onChange={(e) => set(i, e.target.valueAsNumber)}
            />
            <span className="lab-ends">
              <span>{sl.ends[0]}</span>
              <span>{sl.ends[1]}</span>
            </span>
          </div>
        ))}
        <div className="chip-group" role="group" aria-label="Exemplos">
          {PRESETS.map((p) => (
            <button key={p.label} type="button" className="chip small" onClick={() => setV(p.v)}>
              {p.label}
            </button>
          ))}
        </div>
        <p className="lab-note">
          Folga e espera em múltiplos da execução média dos processos; restante em fração do maior; prioridade normalizada
          entre a maior e a menor da entrada.
        </p>
      </div>
      <div className="lab-panel">
        <div className="lab-gauge">
          <svg viewBox="0 0 150 92" aria-hidden="true">
            <path d="M12 82a63 63 0 0 1 126 0" className="gauge-track" />
            <path d="M12 82a63 63 0 0 1 126 0" className="gauge-fill" pathLength={100} strokeDasharray={`${u * 100} 100`} />
            <line x1="75" y1="82" x2={75 + 50 * Math.sin(ang)} y2={82 - 50 * Math.cos(ang)} className="gauge-needle" />
            <circle cx="75" cy="82" r="7" className="gauge-hub" />
          </svg>
          <div>
            <div className="gauge-num" aria-label={`Urgência ${fmt(u)}`}>
              {fmt(u)}
            </div>
            <div className="gauge-verdict">{verdict}</div>
          </div>
        </div>
        <ul className="rule-bars" aria-label="Força de cada regra">
          {rules.map(([name, weight, out]) => (
            <li key={name} className={weight > 0 ? "fire" : ""}>
              <span className="rule-text">
                se {name} → {fmt(out)}
              </span>
              <span className="rule-track">
                <span className="rule-fill" style={{ width: `${weight * 100}%` }} />
              </span>
              <span className="rule-val">{fmt(weight)}</span>
            </li>
          ))}
        </ul>
        <p className="lab-note">
          Para tirar alguém da CPU, o melhor da fila precisa vencer por 0,05 × (1 + sobrecarga), no máximo 0,25. Com
          sobrecarga 1, a margem é <b>0,10</b>: só vale trocar se compensar.
        </p>
      </div>
    </div>
  );
}
