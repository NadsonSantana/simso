import { ALGORITHMS } from "../lib/algorithms";
import { Markdown } from "../lib/markdown";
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
      <article className="slds-card guide-content">
        <div className="slds-card__body slds-card__body_inner slds-text-longform">
          <Markdown source={doc(current.file)} />
          <p className="guide-source slds-text-color_weak">
            Fonte: <code>back-end/docs/{current.file}</code>
          </p>
        </div>
      </article>
    </div>
  );
}
