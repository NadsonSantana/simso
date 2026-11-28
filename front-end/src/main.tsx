import { StrictMode } from "react";
import { createRoot } from "react-dom/client";
// versão não minificada: a .min.css do pacote tem ":nth-child(1of.x)", que o minificador do Vite rejeita
import "@salesforce-ux/design-system/assets/styles/salesforce-lightning-design-system.css";
import "@fontsource-variable/dm-sans";
import "@fontsource-variable/bricolage-grotesque";
import "@fontsource-variable/jetbrains-mono";
import "./styles/tokens.css";
import "./styles/app.css";
import "./styles/stage.css";
import App from "./App.tsx";
import { applyTheme, savedTheme } from "./lib/theme";

// tema escolhido (claro, escuro ou o do sistema), aplicado antes do primeiro render
applyTheme(savedTheme());

createRoot(document.getElementById("root")!).render(
  <StrictMode>
    <App />
  </StrictMode>,
);
