import { useEffect, useRef, useState, type CSSProperties, type ReactNode } from "react";
import assistantSvg from "@salesforce-ux/design-system/assets/images/illustrations/empty-state-assistant.svg?url";
import eventsSvg from "@salesforce-ux/design-system/assets/images/illustrations/empty-state-events.svg?url";
import tasksSvg from "@salesforce-ux/design-system/assets/images/illustrations/empty-state-tasks.svg?url";
import { processColorVar } from "../lib/colors";
import { saveTheme, savedTheme, type ThemeChoice } from "../lib/theme";
import { Icon } from "./slds";

// ---------------------------------------------------------------- tema

// ícones desenhados aqui: o sprite do SLDS 1 não tem sol nem lua
const THEME_ICONS: Record<ThemeChoice, ReactNode> = {
  light: (
    <svg viewBox="0 0 24 24" aria-hidden="true">
      <circle cx="12" cy="12" r="4.5" />
      <path d="M12 2v2.5M12 19.5V22M2 12h2.5M19.5 12H22M4.9 4.9l1.8 1.8M17.3 17.3l1.8 1.8M4.9 19.1l1.8-1.8M17.3 6.7l1.8-1.8" />
    </svg>
  ),
  dark: (
    <svg viewBox="0 0 24 24" aria-hidden="true">
      <path d="M20.5 14.2A8.5 8.5 0 0 1 9.8 3.5a8.5 8.5 0 1 0 10.7 10.7Z" />
    </svg>
  ),
  system: (
    <svg viewBox="0 0 24 24" aria-hidden="true">
      <rect x="3" y="4" width="18" height="12" rx="2" />
      <path d="M8 20h8M12 16v4" />
    </svg>
  ),
};

const THEMES: Array<{ value: ThemeChoice; label: string }> = [
  { value: "light", label: "Tema claro" },
  { value: "dark", label: "Tema escuro" },
  { value: "system", label: "Seguir o tema do sistema" },
];

// alternador compacto no cabeçalho: sol, lua e "sistema"
export function ThemeSwitcher() {
  const [theme, setTheme] = useState<ThemeChoice>(savedTheme);
  return (
    <div className="sim-theme-switcher" role="radiogroup" aria-label="Tema">
      {THEMES.map((t) => (
        <button
          key={t.value}
          type="button"
          role="radio"
          aria-checked={theme === t.value}
          aria-label={t.label}
          title={t.label}
          className={theme === t.value ? "is-active" : ""}
          onClick={() => {
            setTheme(t.value);
            saveTheme(t.value);
          }}
        >
          {THEME_ICONS[t.value]}
        </button>
      ))}
    </div>
  );
}

// ---------------------------------------------------------------- processos

// marcador de identidade: bolinha na cor do processo + o ID (a cor nunca vem sozinha)
export function ProcessChip({ id, index, size = "md" }: { id: string; index: number; size?: "sm" | "md" }) {
  return (
    <span className={`process-chip ${size}`}>
      <span className="process-dot" style={{ background: processColorVar(index) }} aria-hidden="true" />
      {id}
    </span>
  );
}

// ---------------------------------------------------------------- CPU com cara

export type CpuMood = "pronta" | "executando" | "atrasada" | "trocando" | "ociosa" | "fim" | "fim-atraso";

// rostos desenhados no "chip": sorri executando, fica tonta na troca, cochila ociosa
const FACES: Record<CpuMood, ReactNode> = {
  pronta: (
    <>
      <circle cx="51" cy="60" r="4.5" stroke="none" />
      <circle cx="81" cy="60" r="4.5" stroke="none" />
      <path d="M58 80h16" fill="none" />
    </>
  ),
  executando: (
    <>
      <circle cx="51" cy="60" r="4.5" stroke="none" />
      <circle cx="81" cy="60" r="4.5" stroke="none" />
      <path d="M54 78q12 10 24 0" fill="none" />
    </>
  ),
  atrasada: (
    <>
      <circle cx="51" cy="60" r="4.5" stroke="none" />
      <circle cx="81" cy="60" r="4.5" stroke="none" />
      <path d="M44 50l12 4M88 50l-12 4" fill="none" />
      <path d="M56 84q10-7 20 0" fill="none" />
    </>
  ),
  trocando: (
    <>
      <path d="M46 56l10 8M56 56l-10 8M76 56l10 8M86 56l-10 8" fill="none" />
      <circle cx="66" cy="82" r="5" fill="none" />
    </>
  ),
  ociosa: (
    <>
      <path d="M46 62h10M76 62h10" fill="none" />
      <path d="M58 82q8 4 16 0" fill="none" />
      <text x="92" y="44" fontSize="14" fontWeight="800" stroke="none" className="cpu-z">
        z
      </text>
    </>
  ),
  fim: (
    <>
      <path d="M45 62q6-7 12 0M75 62q6-7 12 0" fill="none" />
      <path d="M52 76q14 14 28 0" fill="none" />
    </>
  ),
  "fim-atraso": (
    <>
      <path d="M45 60h12M75 60h12" fill="none" />
      <path d="M56 82h20" fill="none" />
    </>
  ),
};

export function CpuCharacter({ mood }: { mood: CpuMood }) {
  return (
    <div className={`cpu-character mood-${mood}`} aria-hidden="true">
      <svg viewBox="0 0 132 132">
        <path
          className="cpu-pins"
          d="M40 10v12M66 10v12M92 10v12M40 110v12M66 110v12M92 110v12M10 40h12M10 66h12M10 92h12M110 40h12M110 66h12M110 92h12"
        />
        <g className="cpu-chip">
          <rect x="22" y="22" width="88" height="88" rx="18" className="cpu-body" />
          <g className="cpu-face">{FACES[mood]}</g>
        </g>
      </svg>
    </div>
  );
}

// ---------------------------------------------------------------- ilustrações do SLDS

const ILLUSTRATIONS = { tasks: tasksSvg, events: eventsSvg, assistant: assistantSvg };

export function Illustration({ name }: { name: keyof typeof ILLUSTRATIONS }) {
  return <img className="slds-illustration__svg sim-illustration" src={ILLUSTRATIONS[name]} alt="" aria-hidden="true" />;
}

// ---------------------------------------------------------------- número animado

const reduceMotion = () => window.matchMedia("(prefers-reduced-motion: reduce)").matches;

// conta do valor anterior até o novo em ~500 ms
export function CountUp({ value, format }: { value: number; format: (v: number) => string }) {
  const [shown, setShown] = useState(value);
  const from = useRef(value);

  useEffect(() => {
    const start = from.current;
    if (start === value || reduceMotion()) {
      from.current = value;
      const id = requestAnimationFrame(() => setShown(value));
      return () => cancelAnimationFrame(id);
    }
    const t0 = performance.now();
    let frame = 0;
    const tick = (now: number) => {
      const k = Math.min(1, (now - t0) / 500);
      const eased = 1 - Math.pow(1 - k, 3);
      setShown(start + (value - start) * eased);
      if (k < 1) {
        frame = requestAnimationFrame(tick);
      } else {
        from.current = value;
      }
    };
    frame = requestAnimationFrame(tick);
    return () => {
      cancelAnimationFrame(frame);
      from.current = value;
    };
  }, [value]);

  return <>{format(shown)}</>;
}

// ---------------------------------------------------------------- comemoração

// confete em CSS: posições determinísticas, roda uma vez e some
const PIECES = Array.from({ length: 28 }, (_, i) => ({
  left: (i * 37) % 100,
  delay: (i % 7) * 60,
  drift: ((i * 53) % 120) - 60,
  rotate: (i * 97) % 360,
  index: i % 5,
}));

export function Confetti() {
  return (
    <div className="confetti" aria-hidden="true">
      {PIECES.map((p, i) => (
        <span
          key={i}
          style={
            {
              left: `${p.left}%`,
              background: processColorVar(p.index),
              animationDelay: `${p.delay}ms`,
              "--drift": `${p.drift}px`,
              "--spin": `${p.rotate + 360}deg`,
            } as CSSProperties
          }
        />
      ))}
    </div>
  );
}

// aviso que aparece quando a reprodução chega ao fim
export function FinishToast({ misses, total }: { misses: number; total: number }) {
  const ok = misses === 0;
  return (
    <div className={`slds-notify slds-notify_toast sim-finish ${ok ? "slds-theme_success" : "slds-theme_warning"}`} role="status">
      <span className="slds-icon_container slds-m-right_small">
        <Icon name={ok ? "success" : "warning"} size="small" className="sim-finish-icon" />
      </span>
      <h2 className="slds-text-heading_small">
        {ok
          ? `Fim da simulação: os ${total} deadlines foram cumpridos!`
          : `Fim da simulação: ${misses} de ${total} deadlines estouraram.`}
      </h2>
    </div>
  );
}
