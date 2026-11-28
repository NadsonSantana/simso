import { ALGORITHMS } from "../lib/algorithms";
import { Markdown } from "../lib/markdown";
import { Cast, EngineLoop } from "./Cast";
import { FuzzyLab } from "./FuzzyLab";
import { Badge } from "./slds";

// a documentação vem direto de back-end/docs: o mesmo texto do repositório
const docs = import.meta.glob("../../../back-end/docs/*.md", { eager: true, query: "?raw", import: "default" }) as Record<
  string,
  string
>;

function doc(file: string): string {
  const entry = Object.entries(docs).find(([path]) => path.endsWith(`/${file}`));
  return entry ? entry[1] : `Documento ${file} não encontrado.`;
}

const PAGES = [
  { key: "elenco", title: "Elenco e motor", file: "" },
  { key: "engine", title: "Motor de simulação", file: "engine.md" },
  ...ALGORITHMS.map((a) => ({ key: a.id, title: a.title, file: a.doc, preemptive: a.preemptive })),
  { key: "vm", title: "Memória virtual", file: "vm.md" },
];

export function AlgorithmGuide({ page, onPage }: { page: string; onPage: (p: string) => void }) {
  const current = PAGES.find((p) => p.key === page) ?? PAGES[0];
  return (
    <div className="guide">
      <nav className="slds-nav-vertical slds-nav-vertical_shade guide-nav" aria-label="Documentos">
        <div className="slds-nav-vertical__section">
          <h2 className="slds-nav-vertical__title">Documentos</h2>
          <ul>
            {PAGES.map((p) => (
              <li key={p.key} className={`slds-nav-vertical__item ${p.key === current.key ? "slds-is-active" : ""}`}>
                <button
                  type="button"
                  className="slds-nav-vertical__action guide-link"
                  aria-current={p.key === current.key ? "page" : undefined}
                  onClick={() => onPage(p.key)}
                >
                  <span className="slds-truncate">{p.title}</span>
                  {"preemptive" in p && (
                    <Badge variant="lightest">{p.preemptive ? "preemptivo" : "não preemptivo"}</Badge>
                  )}
                </button>
              </li>
            ))}
          </ul>
        </div>
      </nav>

      {current.key === "elenco" ? (
        <div className="guide-showcase">
          <section className="showcase-block" aria-labelledby="t-elenco">
            <div className="showcase-head">
              <span className="sim-eyebrow">O elenco</span>
              <h2 id="t-elenco">Sete personalidades, a mesma CPU</h2>
              <p>Cada carta mostra o Gantt do caso base do enunciado. Clique para ver a regra e os números.</p>
            </div>
            <Cast />
          </section>
          <section className="showcase-block" aria-labelledby="t-motor">
            <div className="showcase-head">
              <span className="sim-eyebrow">O motor</span>
              <h2 id="t-motor">Um laço que gira uma vez por unidade de tempo</h2>
              <p>
                Relógio, sobrecarga, ociosidade e memória virtual são do motor. O algoritmo só responde quem é o próximo e se
                quem está na CPU deve sair. Clique numa estação.
              </p>
            </div>
            <EngineLoop />
          </section>
        </div>
      ) : (
        <div className="guide-showcase">
          {current.key === "fuzzy" && (
            <section className="showcase-block" aria-labelledby="t-lab">
              <div className="showcase-head">
                <span className="sim-eyebrow">Laboratório</span>
                <h2 id="t-lab">Quão urgente é este processo?</h2>
                <p>Mexa nos controles e veja quais das 13 regras disparam. É o mesmo cálculo do escalonador.</p>
              </div>
              <FuzzyLab />
            </section>
          )}
          <article className="slds-card guide-content">
            <div className="slds-card__body slds-card__body_inner slds-text-longform">
              <Markdown source={doc(current.file)} />
              <p className="guide-source slds-text-color_weak">
                Fonte: <code>back-end/docs/{current.file}</code>
              </p>
            </div>
          </article>
        </div>
      )}
    </div>
  );
}
