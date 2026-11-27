// Cor de identidade de cada processo, em ordem fixa (verde-azulado, oliva,
// violeta, laranja, ameixa). Os matizes foram escolhidos para não coincidir com
// nenhum papel da interface (ação, execução, sobrecarga, espera) e validados
// para daltonismo nos dois temas; os valores ficam em --proc-1..5
// (styles/tokens.css). A cor nunca é a única pista: o ID aparece sempre ao
// lado. Do 6º processo em diante, cinza neutro em vez de repetir cores.
export function processColorVar(index: number): string {
  return index >= 0 && index < 5 ? `var(--proc-${index + 1})` : "var(--proc-other)";
}
