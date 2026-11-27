import type { AlgorithmId } from "./algorithms";
import type { SimInput, SimResult } from "./types";

export class SimulationError extends Error {}

// envia a entrada para o servidor C++ (POST /simulate) e devolve um resultado por algoritmo
export async function simulate(input: SimInput, algorithm: AlgorithmId | "all"): Promise<SimResult[]> {
  const body = {
    ...input,
    // molduras = 0 e memória desligada: deixamos o back-end decidir os padrões
    molduras: input.molduras > 0 ? input.molduras : undefined,
    algoritmo: algorithm,
  };

  let response: Response;
  try {
    response = await fetch("/simulate", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(body),
    });
  } catch {
    throw new SimulationError(
      "Não foi possível falar com o servidor. Inicie-o com `make run` na pasta back-end.",
    );
  }

  let data: { resultados?: SimResult[]; erro?: string };
  try {
    data = await response.json();
  } catch {
    throw new SimulationError(
      `O servidor respondeu ${response.status} sem um JSON válido. Ele está rodando na porta 8080?`,
    );
  }

  if (!response.ok || !data.resultados) {
    throw new SimulationError(data.erro ?? `Erro ${response.status} ao simular.`);
  }
  return data.resultados;
}
