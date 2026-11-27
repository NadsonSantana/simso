// Tema da interface: claro, escuro ou o do sistema operacional.
// O SLDS 1 não tem tema escuro oficial: o nosso redefine os styling hooks
// --slds-* quando a classe sim-dark está no <html> (veja styles/app.css).
export type ThemeChoice = "light" | "dark" | "system";

const KEY = "simso:tema";
const media = window.matchMedia("(prefers-color-scheme: dark)");

export function savedTheme(): ThemeChoice {
  try {
    const v = window.localStorage.getItem(KEY);
    if (v === "light" || v === "dark" || v === "system") {
      return v;
    }
  } catch {
    // armazenamento indisponível
  }
  return "system";
}

export function applyTheme(choice: ThemeChoice) {
  const dark = choice === "dark" || (choice === "system" && media.matches);
  document.documentElement.classList.toggle("sim-dark", dark);
  document.documentElement.style.colorScheme = dark ? "dark" : "light";
}

export function saveTheme(choice: ThemeChoice) {
  try {
    window.localStorage.setItem(KEY, choice);
  } catch {
    // o tema só não é lembrado
  }
  applyTheme(choice);
}

// no modo "sistema", acompanha a troca de tema do sistema operacional
media.addEventListener("change", () => {
  if (savedTheme() === "system") {
    applyTheme("system");
  }
});
