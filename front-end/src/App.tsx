import { useEffect, useMemo, useState, type CSSProperties } from "react";
import { AlgorithmGuide } from "./components/AlgorithmGuide";
import { Comparison } from "./components/Comparison";
import { GanttChart, GanttLegend } from "./components/GanttChart";
import { ProcessEditor, SettingsPanel } from "./components/InputPanels";
import { Badge, Card, EmptyState, FormGroup, Notification, Select, Spinner, StandardIcon } from "./components/slds";
import { Confetti, FinishToast, Illustration, ThemeSwitcher } from "./components/playful";
import { CpuStatus, EventLog, PlaybackControls, ResultsTable, SummaryTiles } from "./components/ResultPanels";
import { ALGORITHMS, type AlgorithmId } from "./lib/algorithms";
import { simulate } from "./lib/api";
import { PRESETS } from "./lib/presets";
import { snapshotAt } from "./lib/timeline";
import type { SimInput, SimResult } from "./lib/types";

type Page = "simulador" | "comparativo" | "algoritmos";

const PAGES: Array<{ key: Page; title: string; icon: string; description: string }> = [
  {
    key: "simulador",
    title: "Simulador",
    icon: "process",
    description: "Monte os processos, escolha o algoritmo e acompanhe a CPU instante a instante.",
  },
  {
    key: "comparativo",
    title: "Comparativo",
    icon: "dashboard",
    description: "Os 7 algoritmos com a mesma entrada, lado a lado.",
  },
  {
    key: "algoritmos",
    title: "Algoritmos",
    icon: "knowledge",
    description: "Como o motor e cada política funcionam, direto da documentação do repositório.",
  },
];

const STORAGE_KEY = "simso:entrada";

function initialPage(): Page {
  const h = window.location.hash.replace("#", "").split("/")[0];
  return PAGES.some((p) => p.key === h) ? (h as Page) : "simulador";
}

function initialInput(): SimInput {
  try {
    const saved = window.localStorage.getItem(STORAGE_KEY);
    if (saved) {
      return JSON.parse(saved) as SimInput;
    }
  } catch {
    // armazenamento indisponível: usa o caso base
  }
  return structuredClone(PRESETS[0].input);
}

// atrasa a simulação enquanto o usuário ainda está digitando
function useDebounced<T>(value: T, ms: number): T {
  const [v, setV] = useState(value);
  useEffect(() => {
    const id = setTimeout(() => setV(value), ms);
    return () => clearTimeout(id);
  }, [value, ms]);
  return v;
}

interface RunState<T> {
  key: string | null; // entrada que gerou data/error
  data: T | null;
  error: string | null;
}

// simula sempre que a entrada muda; "loading" é derivado: a última resposta é de outra entrada
function useSimulation<T>(input: SimInput, algorithm: AlgorithmId | "all", enabled: boolean, pick: (r: SimResult[]) => T) {
  const [state, setState] = useState<RunState<T>>({ key: null, data: null, error: null });
  const key = JSON.stringify([input, algorithm]);
  useEffect(() => {
    if (!enabled) {
      return;
    }
    let cancelled = false;
    simulate(input, algorithm)
      .then((r) => !cancelled && setState({ key, data: pick(r), error: null }))
      .catch((e: Error) => !cancelled && setState((s) => ({ key, data: s.data, error: e.message })));
    return () => {
      cancelled = true;
    };
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [key, enabled]);
  return { ...state, loading: enabled && state.key !== key };
}

export default function App() {
  const [page, setPage] = useState<Page>(initialPage);
  const [guidePage, setGuidePage] = useState(() => window.location.hash.split("/")[1] ?? "engine");
  const [input, setInput] = useState<SimInput>(initialInput);
  const [algorithm, setAlgorithm] = useState<AlgorithmId>("rr");
  const [speed, setSpeed] = useState("500");

  useEffect(() => {
    try {
      window.localStorage.setItem(STORAGE_KEY, JSON.stringify(input));
    } catch {
      // sem armazenamento: a entrada só não é lembrada
    }
  }, [input]);

  useEffect(() => {
    window.location.hash = page === "algoritmos" ? `${page}/${guidePage}` : page;
  }, [page, guidePage]);

  // voltar/avançar do navegador e links com #pagina
  useEffect(() => {
    const onHash = () => {
      setPage(initialPage());
      const doc = window.location.hash.split("/")[1];
      if (doc) {
        setGuidePage(doc);
      }
    };
    window.addEventListener("hashchange", onHash);
    return () => window.removeEventListener("hashchange", onHash);
  }, []);

  const debounced = useDebounced(input, 350);
  const single = useSimulation(debounced, algorithm, page === "simulador", (r) => r[0]);
  const compare = useSimulation(debounced, "all", page === "comparativo", (r) => r);
  const result = single.data;
  const makespan = result?.resumo.tempo_total ?? 0;

  // o cursor e a reprodução pertencem a um resultado: resultado novo começa mostrando tudo
  const [pos, setPos] = useState<{ of: SimResult | null; t: number }>({ of: null, t: 0 });
  const [playingOf, setPlayingOf] = useState<SimResult | null>(null);
  const cursor = result && pos.of === result ? pos.t : makespan;
  const playing = result !== null && playingOf === result && cursor < makespan;
  const playedToEnd = result !== null && playingOf === result && cursor >= makespan;

  useEffect(() => {
    if (!playing) {
      return;
    }
    const id = setInterval(() => {
      setPos((p) => ({ of: result, t: Math.min(makespan, (p.of === result ? p.t : makespan) + 1) }));
    }, Number(speed));
    return () => clearInterval(id);
  }, [playing, speed, makespan, result]);

  const snap = useMemo(() => (result ? snapshotAt(result, cursor) : null), [result, cursor]);
  const current = PAGES.find((p) => p.key === page)!;
  const info = ALGORITHMS.find((a) => a.id === algorithm)!;
  const presetKey = PRESETS.find((p) => JSON.stringify(p.input) === JSON.stringify(input))?.key ?? "custom";

  const seek = (t: number) => {
    setPlayingOf(null);
    setPos({ of: result, t: Math.max(0, Math.min(makespan, t)) });
  };

  const togglePlay = () => {
    if (playing) {
      setPlayingOf(null);
      return;
    }
    if (cursor >= makespan) {
      setPos({ of: result, t: 0 });
    }
    setPlayingOf(result);
  };

  const presetPicker = (
    <FormGroup id="preset" label="Entrada">
      <Select
        id="preset"
        value={presetKey}
        onChange={(k) => {
          const p = PRESETS.find((x) => x.key === k);
          if (p) {
            setInput(structuredClone(p.input));
          }
        }}
        options={[
          ...PRESETS.map((p) => ({ value: p.key, label: p.label })),
          ...(presetKey === "custom" ? [{ value: "custom", label: "Personalizada" }] : []),
        ]}
      />
    </FormGroup>
  );

  return (
    <div className="app">
      <header className="slds-global-header sim-global-header">
        <div className="slds-global-header__item sim-brand">
          <span className="brand-mark" aria-hidden="true">
            <span />
            <span />
            <span />
          </span>
          <div>
            <strong>SimSO</strong>
            <small>Simulador de escalonamento de processos</small>
          </div>
        </div>
        <div className="slds-global-header__item sim-header-actions">
          <ThemeSwitcher />
        </div>
      </header>

      <div className="slds-context-bar sim-context-bar">
        <div className="slds-context-bar__primary">
          <div className="slds-context-bar__item slds-no-hover">
            <span className="slds-context-bar__label-action slds-context-bar__app-name">
              <span className="slds-truncate">Sistemas Operacionais</span>
            </span>
          </div>
        </div>
        <nav className="slds-context-bar__secondary" aria-label="Principal">
          <ul className="slds-grid">
            {PAGES.map((p) => (
              <li key={p.key} className={`slds-context-bar__item ${p.key === page ? "slds-is-active" : ""}`}>
                <button
                  type="button"
                  className="slds-context-bar__label-action sim-nav-button"
                  aria-current={p.key === page ? "page" : undefined}
                  onClick={() => {
                    setPage(p.key);
                    window.scrollTo(0, 0);
                  }}
                >
                  {p.key === page && <span className="slds-assistive-text">Página atual:</span>}
                  <span className="slds-truncate">{p.title}</span>
                </button>
              </li>
            ))}
          </ul>
        </nav>
      </div>

      <main className="content">
        <div className="slds-page-header sim-page-header">
          <div className="slds-page-header__row">
            <div className="slds-page-header__col-title">
              <div className="slds-media">
                <div className="slds-media__figure">
                  <StandardIcon name={current.icon} size="medium" className="slds-page-header__icon" />
                </div>
                <div className="slds-media__body">
                  <div className="slds-page-header__name">
                    <div className="slds-page-header__name-title">
                      <h1>
                        <span>SimSO</span>
                        <span className="slds-page-header__title slds-truncate">{current.title}</span>
                      </h1>
                    </div>
                  </div>
                  <p className="slds-page-header__name-meta">{current.description}</p>
                </div>
              </div>
            </div>
            {page !== "algoritmos" && (
              <div className="slds-page-header__col-actions sim-page-actions">
                {presetPicker}
                {page === "simulador" && (
                  <FormGroup id="algorithm" label="Algoritmo">
                    <Select
                      id="algorithm"
                      value={algorithm}
                      onChange={setAlgorithm}
                      options={ALGORITHMS.map((a) => ({ value: a.id, label: a.title }))}
                    />
                  </FormGroup>
                )}
              </div>
            )}
          </div>
        </div>

        <div className="page-body" key={page}>
          {page === "algoritmos" ? (
            <AlgorithmGuide
              page={guidePage}
              onPage={(p) => {
                setGuidePage(p);
                window.scrollTo(0, 0);
              }}
            />
          ) : (
            <div className="stack">
              <div className="input-grid">
                <ProcessEditor input={input} onChange={setInput} />
                <SettingsPanel input={input} onChange={setInput} />
              </div>

              {page === "simulador" && (
                <>
                  {single.error && (
                    <Notification variant="error" title="A simulação não rodou">
                      {single.error}
                    </Notification>
                  )}

                  {!result && single.error && (
                    <Card>
                      <EmptyState illustration={<Illustration name="tasks" />} title="Nada para mostrar ainda">
                        Corrija a entrada acima e a simulação roda sozinha.
                      </EmptyState>
                    </Card>
                  )}

                  {!result && !single.error && (
                    <Card>
                      <EmptyState illustration={<Illustration name="events" />} title="Escalonando os processos…">
                        O Gantt aparece aqui assim que o servidor responder.
                      </EmptyState>
                    </Card>
                  )}

                  {result && snap && (
                    <>
                      <Card
                        icon="timeslot"
                        title={
                          <>
                            Gráfico de Gantt · {info.title}{" "}
                            <Badge variant="lightest">{info.preemptive ? "preemptivo" : "não preemptivo"}</Badge>
                            {single.loading && <Spinner label="Atualizando" />}
                          </>
                        }
                        description={info.summary}
                      >
                        <PlaybackControls
                          cursor={cursor}
                          max={makespan}
                          playing={playing}
                          speed={speed}
                          onSeek={seek}
                          onToggle={togglePlay}
                          onSpeed={setSpeed}
                        />
                        <div className="gantt-stage" style={{ "--tick": `${Math.min(Number(speed), 280)}ms` } as CSSProperties}>
                          <GanttChart key={single.key ?? ""} result={result} cursor={cursor} onSeek={seek} />
                          {playedToEnd && result.resumo.deadlines_perdidos === 0 && <Confetti />}
                        </div>
                        <GanttLegend vm={result.configuracao.memoria_virtual} />
                      </Card>

                      <div className="state-grid">
                        <CpuStatus snap={snap} />
                        <EventLog snap={snap} />
                      </div>

                      {playedToEnd && (
                        <FinishToast misses={result.resumo.deadlines_perdidos} total={result.processos.length} />
                      )}

                      <SummaryTiles result={result} />
                      <ResultsTable result={result} />
                    </>
                  )}
                </>
              )}

              {page === "comparativo" && (
                <>
                  {compare.error && (
                    <Notification variant="error" title="A comparação não rodou">
                      {compare.error}
                    </Notification>
                  )}
                  {compare.data ? (
                    <Comparison results={compare.data} />
                  ) : (
                    !compare.error && (
                      <Card>
                        <EmptyState illustration={<Illustration name="assistant" />} title="Colocando os 7 algoritmos para correr…">
                          A comparação aparece assim que todos terminarem.
                        </EmptyState>
                      </Card>
                    )
                  )}
                </>
              )}
            </div>
          )}
        </div>
      </main>
    </div>
  );
}
