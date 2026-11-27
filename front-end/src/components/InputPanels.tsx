import { processColorVar } from "../lib/colors";
import type { ProcessInput, SimInput } from "../lib/types";
import { Badge, Button, Card, FormGroup, IconButton, NumberInput, SegmentedControl, Toggle } from "./slds";

function nextId(processes: ProcessInput[]): string {
  let n = processes.length + 1;
  const ids = new Set(processes.map((p) => p.id));
  while (ids.has(`P${n}`)) {
    n++;
  }
  return `P${n}`;
}

export function ProcessEditor({ input, onChange }: { input: SimInput; onChange: (next: SimInput) => void }) {
  const { processos } = input;
  const vm = input.memoria_virtual;

  const counts = new Map<string, number>();
  processos.forEach((p) => counts.set(p.id.trim(), (counts.get(p.id.trim()) ?? 0) + 1));

  const update = (index: number, patch: Partial<ProcessInput>) => {
    onChange({ ...input, processos: processos.map((p, i) => (i === index ? { ...p, ...patch } : p)) });
  };

  const add = () => {
    const last = processos[processos.length - 1];
    const chegada = last ? last.chegada + 1 : 0;
    onChange({
      ...input,
      processos: [
        ...processos,
        { id: nextId(processos), chegada, execucao: 3, deadline: chegada + 10, prioridade: 1, num_paginas: vm ? 3 : 0 },
      ],
    });
  };

  return (
    <Card
      icon="process"
      title={
        <>
          Processos <Badge variant="lightest">{processos.length}</Badge>
        </>
      }
      description="Tempos em unidades de tempo (u.t.). Prioridade 1 é a maior; o deadline é absoluto."
      actions={
        <Button icon="add" onClick={add}>
          Adicionar
        </Button>
      }
      flush
    >
      <div className="sim-table-wrap">
        <table className="slds-table slds-table_cell-buffer slds-table_bordered process-editor">
          <thead>
            <tr className="slds-line-height_reset">
              <th scope="col">ID</th>
              <th scope="col" className="num">Chegada</th>
              <th scope="col" className="num">Execução</th>
              <th scope="col" className="num">Deadline</th>
              <th scope="col" className="num">Prioridade</th>
              {vm && <th scope="col" className="num">Páginas</th>}
              <th scope="col">
                <span className="slds-assistive-text">Ações</span>
              </th>
            </tr>
          </thead>
          <tbody>
            {processos.map((p, i) => {
              const duplicate = (counts.get(p.id.trim()) ?? 0) > 1 || p.id.trim() === "";
              return (
                <tr key={i} className="row-pop">
                  <td>
                    <div className={`slds-form-element sim-id-cell ${duplicate ? "slds-has-error" : ""}`}>
                      <span className="process-dot" style={{ background: processColorVar(i) }} aria-hidden="true" />
                      <input
                        className="slds-input sim-input-id"
                        value={p.id}
                        aria-label={`ID do processo ${i + 1}`}
                        aria-invalid={duplicate}
                        title={duplicate ? "O ID precisa ser único e não vazio" : undefined}
                        onChange={(e) => update(i, { id: e.target.value })}
                      />
                    </div>
                  </td>
                  <td className="num">
                    <NumberInput width="xs" value={p.chegada} aria-label={`Chegada de ${p.id}`} onChange={(v) => update(i, { chegada: v })} />
                  </td>
                  <td className="num">
                    <NumberInput width="xs" min={1} value={p.execucao} aria-label={`Execução de ${p.id}`} onChange={(v) => update(i, { execucao: v })} />
                  </td>
                  <td className="num">
                    <NumberInput width="xs" value={p.deadline} aria-label={`Deadline de ${p.id}`} onChange={(v) => update(i, { deadline: v })} />
                  </td>
                  <td className="num">
                    <NumberInput width="xs" min={1} value={p.prioridade} aria-label={`Prioridade de ${p.id}`} onChange={(v) => update(i, { prioridade: v })} />
                  </td>
                  {vm && (
                    <td className="num">
                      <NumberInput width="xs" value={p.num_paginas} aria-label={`Páginas de ${p.id}`} onChange={(v) => update(i, { num_paginas: v })} />
                    </td>
                  )}
                  <td className="actions">
                    <IconButton
                      icon="delete"
                      variant="bare"
                      label={`Remover ${p.id}`}
                      disabled={processos.length <= 1}
                      onClick={() => onChange({ ...input, processos: processos.filter((_, j) => j !== i) })}
                    />
                  </td>
                </tr>
              );
            })}
          </tbody>
        </table>
      </div>
    </Card>
  );
}

export function SettingsPanel({ input, onChange }: { input: SimInput; onChange: (next: SimInput) => void }) {
  const set = <K extends keyof SimInput>(key: K, value: SimInput[K]) => onChange({ ...input, [key]: value });
  const totalPages = input.processos.reduce((s, p) => s + p.num_paginas, 0);
  const withPages = input.processos.filter((p) => p.num_paginas > 0).length;
  const autoFrames = Math.max(Math.ceil(totalPages / 2), withPages);

  return (
    <Card icon="scheduling_policy" title="Parâmetros" description="Valem para todos os algoritmos.">
      <div className="settings-grid">
        <FormGroup id="quantum" label="Quantum" description="Round-Robin.">
          <NumberInput id="quantum" min={1} value={input.quantum} onChange={(v) => set("quantum", v)} />
        </FormGroup>
        <FormGroup id="fatia" label="Fatia do CFS-Sim" description="Δt entre reavaliações.">
          <NumberInput id="fatia" min={1} value={input.fatia_cfs} onChange={(v) => set("fatia_cfs", v)} />
        </FormGroup>
        <FormGroup id="sobrecarga" label="Sobrecarga de contexto" description="u.t. por troca; conta como CPU ociosa.">
          <NumberInput id="sobrecarga" value={input.sobrecarga_contexto} onChange={(v) => set("sobrecarga_contexto", v)} />
        </FormGroup>
        <div className="span-all">
          <SegmentedControl
            label="Cobrar sobrecarga em"
            value={input.sobrecarga_modo}
            onChange={(v) => set("sobrecarga_modo", v)}
            options={[
              { value: "troca", label: "Toda troca" },
              { value: "preempcao", label: "Só preempção" },
            ]}
          />
        </div>
      </div>

      <hr className="sim-divider" />

      <Toggle
        label="Memória virtual"
        description="Page faults bloqueiam o processo por custo_disco e liberam a CPU."
        checked={input.memoria_virtual}
        onChange={(v) =>
          onChange({
            ...input,
            memoria_virtual: v,
            custo_disco: v && input.custo_disco === 0 ? 3 : input.custo_disco,
            processos:
              v && withPages === 0 ? input.processos.map((p) => ({ ...p, num_paginas: 3 })) : input.processos,
          })
        }
      />

      {input.memoria_virtual && (
        <div className="settings-grid vm-settings">
          <FormGroup id="disco" label="Custo de disco" description="u.t. de espera por page fault.">
            <NumberInput id="disco" value={input.custo_disco} onChange={(v) => set("custo_disco", v)} />
          </FormGroup>
          <FormGroup id="molduras" label="Molduras" description={`0 = automático (${autoFrames}).`}>
            <NumberInput id="molduras" value={input.molduras} onChange={(v) => set("molduras", v)} />
          </FormGroup>
          <FormGroup id="seed" label="Seed" description="Sorteio das páginas acessadas.">
            <NumberInput id="seed" value={input.seed} onChange={(v) => set("seed", v)} />
          </FormGroup>
          <div className="span-all">
            <SegmentedControl
              label="Substituição de páginas"
              value={input.substituicao}
              onChange={(v) => set("substituicao", v)}
              options={[
                { value: "LRU", label: "LRU" },
                { value: "FIFO", label: "FIFO" },
              ]}
            />
          </div>
        </div>
      )}
    </Card>
  );
}
