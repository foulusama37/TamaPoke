// Teste do servidor de salas: duas "placas" falsas contra o `wrangler dev`.
//   npx wrangler dev --port 8787     (noutro terminal)
//   node teste.mjs [http://127.0.0.1:8787]
// Sai com codigo 1 se alguma verificacao falhar.

const BASE = process.argv[2] || "http://127.0.0.1:8787";
const WS = BASE.replace(/^http/, "ws");
let falhas = 0;
const ok = (c, msg) => { console.log((c ? "  ok  " : "  FALHOU ") + msg); if (!c) falhas++; };
const espera = (ms) => new Promise((r) => setTimeout(r, ms));

// Uma placa: guarda o que chega (texto e binario) e como fechou.
function placa(codigo, papel) {
  const ws = new WebSocket(`${WS}/v1/sala/${codigo}?papel=${papel}`);
  ws.binaryType = "arraybuffer";
  const p = { ws, textos: [], bins: [], fechou: null };
  ws.onmessage = (e) => {
    if (typeof e.data === "string") p.textos.push(e.data);
    else p.bins.push(new Uint8Array(e.data));
  };
  ws.onclose = (e) => { p.fechou = e.code; };
  p.aberta = new Promise((r, j) => { ws.onopen = r; ws.onerror = j; });
  return p;
}
const ate = async (cond, ms = 3000) => {
  for (let t = 0; t < ms && !cond(); t += 20) await espera(20);
  return cond();
};

const cod = "K" + Math.floor(Math.random() * 8 + 2) + "P" + Math.floor(Math.random() * 8 + 2);

const r = await fetch(`${BASE}/v1`);
ok(r.ok && (await r.text()).startsWith("tamapoke-salas"), "GET /v1 responde");
ok((await fetch(`${BASE}/v1/sala/IO01?papel=a`)).status === 400, "codigo com I/O/0/1 e recusado");

const a = placa(cod, "a");
await a.aberta;
ok(await ate(() => a.textos.includes("ok")), "anfitria entra: ok");

const a2 = placa(cod, "a");
ok(await ate(() => a2.textos.includes("ocupada") && a2.fechou !== null), "2a anfitria no mesmo codigo: ocupada e fecha");

const sem = placa("ZZ" + cod.slice(2), "c");
ok(await ate(() => sem.textos.includes("nao_existe") && sem.fechou !== null), "convidada sem anfitria: nao_existe");

const c = placa(cod, "c");
await c.aberta;
ok(await ate(() => c.textos.includes("ok") && c.textos.includes("par")), "convidada entra: ok + par");
ok(await ate(() => a.textos.includes("par")), "anfitria recebe par");

const c2 = placa(cod, "c");
ok(await ate(() => c2.textos.includes("ocupada") && c2.fechou !== null), "3a placa: ocupada");

const pac = new Uint8Array(250).map((_, i) => (i * 7) & 255);
a.ws.send(pac);
ok(await ate(() => c.bins.length === 1), "pacote da anfitria chega a convidada");
ok(c.bins[0] && c.bins[0].length === 250 && c.bins[0].every((v, i) => v === pac[i]), "chega igual, byte a byte");
c.ws.send(new Uint8Array([1, 2, 3]));
ok(await ate(() => a.bins.length === 1 && a.bins[0][2] === 3), "e no sentido contrario");
ok(a.bins.length === 1, "quem manda nao recebe o proprio pacote");

c.ws.send("ping");
ok(await ate(() => c.textos.includes("pong")), "ping -> pong");

// rajada normal (uma troca manda poucos por segundo): passa
for (let i = 0; i < 20; i++) a.ws.send(new Uint8Array([i]));
ok(await ate(() => c.bins.length === 21), "20 pacotes seguidos chegam todos, em ordem");
ok(c.bins.slice(1).every((b, i) => b[0] === i), "na ordem");

// a convidada sai: a anfitria e avisada
c.ws.close();
ok(await ate(() => a.textos.includes("saiu")), "convidada sai: anfitria recebe saiu");

// pacote grande demais fecha quem mandou
a.ws.send(new Uint8Array(300));
ok(await ate(() => a.fechou !== null), "pacote de 300 bytes: fecha a conexao (" + a.fechou + ")");

// rajada abusiva fecha
const b = placa("R" + cod.slice(1), "a");
await b.aberta;
await ate(() => b.textos.includes("ok"));
for (let i = 0; i < 100; i++) b.ws.send(new Uint8Array([i]));
ok(await ate(() => b.fechou !== null), "100 pacotes no mesmo segundo: fecha (" + b.fechou + ")");

// depois de a anfitria sair, o codigo volta a estar livre
await espera(300);
const a3 = placa(cod, "a");
await a3.aberta;
ok(await ate(() => a3.textos.includes("ok")), "codigo livre de novo depois que todos saem");
a3.ws.close();

console.log(falhas ? `\n${falhas} FALHA(S)` : "\ntudo certo");
process.exit(falhas ? 1 : 0);
