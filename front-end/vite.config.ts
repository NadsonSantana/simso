import { defineConfig } from "vite";
import react from "@vitejs/plugin-react";

// https://vite.dev/config/
export default defineConfig({
  plugins: [react()],
  server: {
    // os casos (../casos) e a documentação (../back-end/docs) são lidos direto do repositório
    fs: { allow: [".."] },
    // em desenvolvimento, o Vite repassa a API para o servidor C++ (make run)
    proxy: {
      "/simulate": "http://127.0.0.1:8080",
      "/health": "http://127.0.0.1:8080",
    },
  },
});
