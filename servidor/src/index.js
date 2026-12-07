// TamaPoke: salas online (troca e batalha pela internet).
//
// O servidor e um CANO entre duas placas. Nao entende os pacotes: cada um ja
// leva dentro quem mandou (e a placa filtra o que e dela), igual ao ESP-NOW.
// Aqui so se garante que uma sala tem no maximo DUAS placas e que o que uma
// manda chega a outra.
//
//   wss://.../v1/sala/K7P2?papel=a   anfitria (quem mostra o codigo)
//   wss://.../v1/sala/K7P2?papel=c   convidada (quem digita o codigo)
//
// Pacotes do jogo = frames BINARIOS (ate 256 bytes, como no radio).
// Avisos do servidor = frames de TEXTO:
//   "ok"          entrou na sala
//   "par"         as duas estao la (vai para as duas)
//   "saiu"        a outra desconectou
//   "ocupada"     ja tem anfitria (gere outro codigo) / ja tem convidada
//   "nao_existe"  convidada num codigo sem anfitria
//   "pong"        resposta a "ping"
// Depois de "ocupada"/"nao_existe" o servidor fecha a conexao.
//
// Nada e guardado: a sala vive enquanto alguem estiver ligado e some sozinha.

import { DurableObject } from "cloudflare:workers";

const CODIGO = /^[A-HJ-NP-Z2-9]{4}$/;   // sem I, O, 0, 1: nao se confundem na tela
const TAM_MAX = 256;                     // = TAM do troca_radio.cpp
const POR_SEGUNDO = 40;                  // o protocolo manda bem menos que isso
const VIDA_MS = 2 * 60 * 60 * 1000;      // uma sala aberta ha 2 h ja acabou

export default {
  async fetch(req, env) {
    const url = new URL(req.url);
    if (url.pathname === "/v1" || url.pathname === "/v1/")
      return new Response("tamapoke-salas v1\n");
    const m = url.pathname.match(/^\/v1\/sala\/([^/]+)$/);
    if (!m) return new Response("nao encontrado\n", { status: 404 });
    const codigo = m[1].toUpperCase();
    if (!CODIGO.test(codigo)) return new Response("codigo invalido\n", { status: 400 });
    const papel = url.searchParams.get("papel");
    if (papel !== "a" && papel !== "c") return new Response("papel invalido\n", { status: 400 });
    if (req.headers.get("Upgrade") !== "websocket")
      return new Response("precisa de websocket\n", { status: 426 });
    const sala = env.SALAS.get(env.SALAS.idFromName(codigo));
    return sala.fetch(req);
  },
};

export class Sala extends DurableObject {
  async fetch(req) {
    const papel = new URL(req.url).searchParams.get("papel");
    const par = new WebSocketPair();
    const [cliente, servidor] = Object.values(par);

    const temA = this.ctx.getWebSockets("a").length > 0;
    const temC = this.ctx.getWebSockets("c").length > 0;
    let recusa = null;
    if (papel === "a" && temA) recusa = "ocupada";
    if (papel === "c" && !temA) recusa = "nao_existe";
    if (papel === "c" && temC) recusa = "ocupada";

    if (recusa) {
      // Aceita so para dizer por que nao: a placa mostra a frase certa.
      servidor.accept();
      servidor.send(recusa);
      servidor.close(4000, recusa);
      return new Response(null, { status: 101, webSocket: cliente });
    }

    this.ctx.acceptWebSocket(servidor, [papel]);
    servidor.serializeAttachment({ papel, seg: 0, n: 0 });
    servidor.send("ok");
    if (papel === "c") for (const ws of this.ctx.getWebSockets()) ws.send("par");
    if (papel === "a") await this.ctx.storage.setAlarm(Date.now() + VIDA_MS);
    return new Response(null, { status: 101, webSocket: cliente });
  }

  outra(ws) {
    const meu = ws.deserializeAttachment().papel;
    return this.ctx.getWebSockets(meu === "a" ? "c" : "a");
  }

  async webSocketMessage(ws, msg) {
    if (typeof msg === "string") {
      if (msg === "ping") ws.send("pong");
      return;
    }
    if (msg.byteLength === 0 || msg.byteLength > TAM_MAX) {
      ws.close(1009, "grande");
      return;
    }
    // Teto por segundo: uma placa com defeito (ou alguem a brincar) nao
    // gasta a cota do dia de todo mundo.
    const a = ws.deserializeAttachment();
    const seg = Math.floor(Date.now() / 1000);
    if (seg !== a.seg) { a.seg = seg; a.n = 0; }
    if (++a.n > POR_SEGUNDO) { ws.close(1008, "rapido"); return; }
    ws.serializeAttachment(a);
    for (const o of this.outra(ws)) o.send(msg);
  }

  async webSocketClose(ws, code) {
    for (const o of this.outra(ws)) o.send("saiu");
    try { ws.close(1000, "tchau"); } catch (_) {}
  }

  async webSocketError(ws) {
    await this.webSocketClose(ws, 1011);
  }

  async alarm() {
    for (const ws of this.ctx.getWebSockets()) ws.close(4001, "tempo");
  }
}
