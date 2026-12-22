// CINELINE web client. It speaks the same JSON Lines protocol as the CLI: every user action
// becomes one request frame {id, action, data}, and the matching response is found by id.
// The bridge relays frames over TCP unchanged and reports send/receive times and byte counts,
// which the Network Inspector shows next to each frame.
"use strict";

const $ = (sel, el = document) => el.querySelector(sel);
const esc = v => String(v ?? "").replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]));
const utf8 = new TextEncoder();
const frameBytes = obj => utf8.encode(JSON.stringify(obj)).length + 1;
const pad = (n, w = 2) => String(n).padStart(w, "0");
const clock = t => { const d = new Date(t); return `${pad(d.getHours())}:${pad(d.getMinutes())}:${pad(d.getSeconds())}.${pad(d.getMilliseconds(), 3)}`; };
const ms = v => v == null ? "…" : (v < 10 ? v.toFixed(1) : Math.round(v)) + " ms";
const kb = n => n >= 1024 ? (n / 1024).toFixed(1) + " KB" : n + " B";
const IDLE_LIMIT_MS = 30 * 60 * 1000;
const MAX_FRAME = 4096;

const S = {
  ws: null, bridge: false, tcp: false, local: "", remote: "", openedAt: 0, connectMs: 0,
  host: localStorage.getItem("cineline.host") || "127.0.0.1", port: localStorage.getItem("cineline.port") || "43636",
  nextId: 1, frames: [], byId: new Map(), queue: [], selected: null, pinned: false, rawDir: "req", reveal: false,
  lastSend: 0, user: "", userId: 0, role: "GUEST", view: "connect", notice: null, authTab: "login",
  auth: { username: "", password: "" },
  movies: new Map(),
  browse: { query: "", movies: null, showings: [], next: null, title: "All showings", mode: "browse", movieId: 0,
            filters: { genre: "", location: "", date: "", time: "" } },
  seats: { showing: null, rows: 0, cols: 0, booked: [], snapshot: null, sel: [], lost: "", booking: 0 },
  tickets: { items: [], loaded: false, confirm: 0, busy: false },
  sched: { theaters: [], showings: [], date: "", locked: new Set(), ghosts: [], edit: null, movieId: 0, find: "",
           slots: [], form: { title: "", genre: "", duration: "", description: "" }, loaded: false },
  admin: { ledger: new Map(), username: "", password: "", role: "BUYER", userId: "", newRole: "BUYER",
           cinemas: [], theaters: [], cName: "", cLoc: "", tCinema: "", tName: "", tRows: "", tCols: "" },
};

/* ---------------- Bridge and protocol ---------------- */

function openBridge() {
  const ws = new WebSocket(`ws://${location.host}/ws`);
  S.ws = ws;
  ws.onopen = () => { S.bridge = true; $("#offline").hidden = true; render(); };
  ws.onclose = () => {
    S.bridge = false; $("#offline").hidden = false;
    if (S.tcp) onClosed({ reason: "bridge stopped" });
    setTimeout(openBridge, 2000);
  };
  ws.onmessage = e => {
    const ev = JSON.parse(e.data);
    if (ev.op === "open") onOpen(ev);
    else if (ev.op === "closed") onClosed(ev);
    else if (ev.op === "sent") onSent(ev);
    else if (ev.op === "recv") onRecv(ev);
    else if (ev.op === "error") { S.notice = { kind: "err", code: "BRIDGE", text: ev.message }; render(); }
    else if (ev.op === "partial") { S.notice = { kind: "err", code: "PARTIAL FRAME", text: `Connection closed with ${ev.bytes} bytes and no LF.` }; render(); }
  };
}

function onOpen(ev) {
  Object.assign(S, { tcp: true, local: ev.local, remote: ev.remote, openedAt: Date.now(), connectMs: ev.connect_ms, notice: null });
  render();
}

function onClosed(ev) {
  const wasIn = S.role !== "GUEST";
  S.tcp = false;
  for (const f of S.queue.splice(0)) f.resolve?.({ status: "ERROR", error: { code: "CONNECTION_CLOSED", message: ev.reason } });
  for (const f of S.frames) if (!f.res && f.resolve) f.resolve({ status: "ERROR", error: { code: "CONNECTION_CLOSED", message: ev.reason } });
  resetUser();
  S.view = "connect";
  S.notice = S.busy ? { kind: "err", code: "SERVER_BUSY", text: S.busy }
    : { kind: "err", code: "CONNECTION CLOSED", text: ev.reason + (wasIn ? ". Connect and sign in again." : ".") };
  S.busy = "";
  render();
}

function onSent(ev) {
  const f = S.queue.find(q => q.line === ev.line && q.tSend == null);
  if (f) { f.tSend = ev.t; f.reqBytes = ev.bytes; }
  renderInspector();
}

function onRecv(ev) {
  let res;
  try { res = JSON.parse(ev.line); } catch { res = null; }
  let f = res && res.id != null ? S.byId.get(res.id) : null;
  if (!f) {
    f = { id: null, req: null, line: "", tSend: null, reqBytes: 0 };
    S.frames.push(f);
  }
  Object.assign(f, { res: res || { status: "ERROR", error: { code: "BAD_FRAME", message: "Unparseable response" } }, resLine: ev.line, resBytes: ev.bytes, tRecv: ev.t, fresh: true });
  S.queue = S.queue.filter(q => q !== f);
  if (res?.error?.code === "SERVER_BUSY") S.busy = res.error.message;
  if (!S.pinned) { S.selected = f; S.rawDir = "res"; }
  f.resolve?.(f.res);
  renderInspector();
  renderTop();
}

function request(action, data = {}) {
  if (!S.tcp) return Promise.resolve({ status: "ERROR", error: { code: "NOT_CONNECTED", message: "Connect to the server first." } });
  const id = S.nextId++;
  const req = { id, action, data };
  const line = JSON.stringify(req);
  const f = { id, req, line, tSend: null, reqBytes: utf8.encode(line).length + 1, res: null, tRecv: null };
  S.frames.push(f); S.byId.set(id, f); S.queue.push(f);
  if (!S.pinned) { S.selected = f; S.rawDir = "req"; }
  S.lastSend = Date.now();
  S.ws.send(JSON.stringify({ op: "send", line }));
  renderInspector();
  return new Promise(resolve => { f.resolve = resolve; });
}

const ok = res => res.status === "OK";
function fail(res) { S.notice = { kind: "err", code: res.error.code, text: res.error.message, id: res.id }; }
function done(code, text) { S.notice = { kind: "ok", code, text }; }

async function pages(action, data, key) {
  const items = [];
  let after = null;
  for (;;) {
    const res = await request(action, after ? { ...data, after_id: after } : data);
    if (!ok(res)) return { res, items };
    items.push(...res.data[key]);
    after = res.data.next_after_id;
    if (!after) return { res, items };
  }
}

/* ---------------- Inspector ---------------- */

function summary(f) {
  if (!f.res) return "waiting…";
  if (f.res.status === "ERROR") return "ERROR";
  const d = f.res.data || {}, a = f.req?.action;
  if (a === "LOGIN") return "OK · " + d.role;
  if (a === "REGISTER" || a === "CREATE_USER") return "OK · user_id " + d.user_id;
  if (a === "SEARCH_MOVIES") return `OK · ${d.movies.length} movie${d.movies.length === 1 ? "" : "s"}`;
  if (a === "BROWSE_MOVIES" || a === "GET_SHOWINGS") return `OK · ${d.showings.length} rows`;
  if (a === "GET_SEATS") return `OK · ${d.booked.length} booked`;
  if (a === "BOOK_TICKETS") return "OK · booking #" + d.booking_id;
  if (a === "LIST_BOOKINGS") return `OK · ${d.bookings.length} booking${d.bookings.length === 1 ? "" : "s"}`;
  if (a === "CANCEL_BOOKING") return `OK · #${d.booking_id} cancelled`;
  if (a === "LIST_THEATERS") return `OK · ${d.theaters.length} rooms`;
  if (a === "LIST_CINEMAS") return `OK · ${d.cinemas.length} cinemas`;
  if (a === "ADD_CINEMA") return "OK · cinema_id " + d.cinema_id;
  if (a === "ADD_THEATER") return "OK · theater_id " + d.theater_id;
  if (a === "ADD_MOVIE") return "OK · movie_id " + d.movie_id;
  if (a === "ADD_SHOWING") return `OK · ${d.showing_ids.length} showings`;
  if (a === "SET_ROLE") return "OK · " + d.role;
  return "OK";
}

function note(f) {
  if (!f.res) return "in flight";
  if (f.res.status === "ERROR") return f.res.error.code;
  const a = f.req?.action, d = f.res.data || {};
  if (d.next_after_id) return "more · next_after_id " + d.next_after_id;
  if (a === "LOGIN" || a === "REGISTER" || a === "CREATE_USER") return "password in clear";
  if (a === "BOOK_TICKETS" || a === "ADD_SHOWING" || a === "ADD_MOVIE" || a === "UPDATE_SHOWING" || a === "CANCEL_BOOKING") return "committed";
  return "round trip";
}

function highlight(line) {
  let s = esc(line);
  if (!S.reveal) s = s.replace(/(&quot;password&quot;:&quot;)((?:[^&]|&(?!quot;))*)(&quot;)/g, (m, a, b, c) => a + '<span class="m">' + "•".repeat(Math.min(b.length, 16)) + "</span>" + c);
  return s.replace(/&quot;([A-Za-z_]+)&quot;:/g, '&quot;<span class="k">$1</span>&quot;:');
}

function renderInspector() {
  const el = $("#inspector");
  const sent = S.frames.filter(f => f.tSend != null), got = S.frames.filter(f => f.res);
  const up = sent.reduce((n, f) => n + f.reqBytes, 0), down = got.reduce((n, f) => n + (f.resBytes || 0), 0);
  const rtts = got.filter(f => f.tSend != null).map(f => f.tRecv - f.tSend);
  const errors = got.filter(f => f.res.status === "ERROR").length;
  const scroller = $(".frames", el), atBottom = !scroller || scroller.scrollHeight - scroller.scrollTop - scroller.clientHeight < 40;
  const keepScroll = scroller ? scroller.scrollTop : 0;

  const tickets = S.frames.map((f, i) => {
    const err = f.res?.status === "ERROR", rtt = f.res && f.tSend != null ? f.tRecv - f.tSend : null;
    const reqB = f.reqBytes || 0, resB = f.resBytes || 0;
    return `<div class="tk ${err ? "err" : ""} ${f.res ? "" : "pending"} ${f === S.selected ? "on" : ""} ${f.fresh ? "fresh" : ""}" data-act="pick" data-i="${i}">
      <div class="no">NO.<b>${f.id == null ? "—" : pad(f.id)}</b></div>
      <div class="rows">
        ${f.req ? `<div class="fr"><span>↑</span><span class="t">${f.tSend ? clock(f.tSend) : "sending"}</span><span class="a">${esc(f.req.action)}</span><span class="sz">${reqB} B<span class="bar"><i style="width:${Math.max(reqB / MAX_FRAME * 100, .8)}%"></i></span></span></div>` : ""}
        <div class="fr"><span>↓</span><span class="t">${f.tRecv ? clock(f.tRecv) : "—"}</span><span class="a ${err ? "r" : ""}">${esc(summary(f))}</span><span class="sz">${f.res ? resB + " B" : ""}<span class="bar"><i style="width:${f.res ? Math.max(resB / MAX_FRAME * 100, .8) : 0}%"></i></span></span></div>
        <div class="rtt"><span>${esc(note(f))}</span><b>${ms(rtt)}</b></div>
      </div></div>`;
  }).join("");
  S.frames.forEach(f => { f.fresh = false; });

  const f = S.selected;
  const line = f ? (S.rawDir === "res" ? f.resLine : f.line) : "";
  const bytes = f ? (S.rawDir === "res" ? f.resBytes : f.reqBytes) || 0 : 0;
  const hasSecret = /"password":/.test(line || "");
  const idleLeft = S.tcp && S.lastSend ? Math.max(0, IDLE_LIMIT_MS - (Date.now() - S.lastSend)) : IDLE_LIMIT_MS;

  el.innerHTML = `
    <div class="ins-head"><h2>NETWORK INSPECTOR</h2><span class="proto">TCP · JSON Lines · ≤ ${MAX_FRAME} B</span></div>
    <div class="stats">
      <div class="stat"><div class="k">Sent</div><div class="v">${sent.length}<small>frames</small></div></div>
      <div class="stat"><div class="k">Received</div><div class="v">${got.length}<small>frames</small></div></div>
      <div class="stat"><div class="k">Traffic</div><div class="v">${kb(up + down).replace(/ (K?B)$/, "<small>$1</small>")}</div></div>
      <div class="stat"><div class="k">Avg RTT</div><div class="v">${rtts.length ? ms(rtts.reduce((a, b) => a + b, 0) / rtts.length).replace(" ms", "<small>ms</small>") : "—"}</div></div>
      <div class="stat err"><div class="k">Errors</div><div class="v">${errors}</div></div>
      <div class="stat idle"><div class="k">Idle timeout</div><div class="v" id="idle">${S.tcp ? fmtLeft(idleLeft) : "—"}</div></div>
    </div>
    <div class="frames">${tickets || `<div class="empty">No frames yet. Every action you take sends one request and receives one response.</div>`}</div>
    <div class="raw">
      <div class="hd"><span class="tabs2">
          <button data-act="dir" data-dir="req" class="${S.rawDir === "req" ? "on" : ""}" ${f?.req ? "" : "disabled"}>↑ REQUEST</button>
          <button data-act="dir" data-dir="res" class="${S.rawDir === "res" ? "on" : ""}" ${f?.res ? "" : "disabled"}>↓ RESPONSE</button>
          ${f ? `<span style="align-self:center">NO. ${f.id == null ? "—" : pad(f.id)}</span>` : ""}</span>
        <span>${hasSecret ? `<button class="btn link" data-act="reveal" style="font-size:11px">${S.reveal ? "hide password" : "password masked · show"}</button> · ` : ""}<span class="num">${bytes} / ${MAX_FRAME} B</span></span></div>
      <div class="receipt">${line ? highlight(line) + '<span class="lf">↵ LF</span>' : '<span class="m">Select a frame to see its raw bytes.</span>'}</div>
      <div class="bytes"><span>0</span><div class="track"><i style="width:${bytes / MAX_FRAME * 100}%"></i></div><span>${MAX_FRAME} B limit</span></div>
    </div>
    <div class="sock">
      <div>CLIENT<b>${esc(S.local || "—")}</b>↑ ${kb(up)} sent</div>
      <div class="mid">TCP<i></i>${S.tcp ? "ESTABLISHED" : "CLOSED"}</div>
      <div class="r">SERVER<b>${esc(S.remote || S.host + ":" + S.port)}</b>↓ ${kb(down)} received</div>
    </div>`;
  const sc = $(".frames", el);
  sc.scrollTop = atBottom ? sc.scrollHeight : keepScroll;
}

function fmtLeft(msLeft) { const s = Math.ceil(msLeft / 1000); return `${pad(Math.floor(s / 60))}:${pad(s % 60)}`; }

/* ---------------- Top bar ---------------- */

const NAV = { GUEST: [], BUYER: [["browse", "BROWSE"], ["seats", "SEATS"], ["tickets", "MY TICKETS"]], MANAGER: [["schedule", "SCHEDULE"]], ADMIN: [["admin", "ACCOUNTS & VENUES"]] };

function renderTop() {
  const last = [...S.frames].reverse().find(f => f.res && f.tSend != null);
  const up = S.tcp ? Math.floor((Date.now() - S.openedAt) / 1000) : 0;
  $("#top").innerHTML = `
    <div class="logo"><i></i>CINELINE</div>
    <nav class="nav">${NAV[S.role].map(([v, t]) => `<a data-act="go" data-view="${v}" class="${S.view === v ? "on" : ""}">${t}</a>`).join("")}</nav>
    <div class="spacer"></div>
    <div class="conn ${S.tcp ? "" : "off"}"><span class="pulse"></span>${esc(S.tcp ? S.remote : "not connected")}${S.tcp ? ` <span style="opacity:.5">·</span> connected <span class="num" id="uptime">${pad(Math.floor(up / 3600))}:${pad(Math.floor(up / 60) % 60)}:${pad(up % 60)}</span>` : ""}</div>
    <div class="kv">last RTT <b class="num">${last ? ms(last.tRecv - last.tSend) : "—"}</b></div>
    ${S.role === "GUEST" ? `<div class="user guest">not signed in</div>` : `<button class="user btnlike" data-act="logout" title="Sign out">${esc(S.user)} · ${S.role} · sign out</button>`}`;
}

/* ---------------- Views ---------------- */

function noticeHtml() {
  const n = S.notice;
  if (!n) return "";
  return `<div class="notice slide ${n.kind === "ok" ? "ok" : n.kind === "info" ? "info" : ""}"><span class="code">${esc(n.code)}</span><span class="grow">${esc(n.text)}</span>${n.action ? `<button class="btn link act" data-act="${n.action}">${esc(n.actionText)}</button>` : ""}${n.id ? `<span class="ref">id ${n.id}</span>` : ""}<button class="btn link" data-act="dismiss" style="color:var(--ink-soft);text-decoration:none">×</button></div>`;
}

function viewConnect() {
  const login = S.authTab === "login";
  return `<div class="split">
    <div class="poster">
      <div class="shapes"><div class="c"></div><div class="s"></div><div class="q"></div><div class="l"></div></div>
      <div class="top-txt"><h1>Box<br>office<br>over TCP</h1><div class="sub">CINEMA SEAT BOOKING · IT4062</div></div>
      <div class="bot-txt spec">
        <span>TRANSPORT</span><span>TCP / IPv4</span><span>FRAMING</span><span>JSON Lines, LF-terminated</span>
        <span>MAX FRAME</span><span>${MAX_FRAME} B</span><span>MODEL</span><span>one pthread per client</span><span>ACTIONS</span><span>19</span>
      </div>
    </div>
    <div class="form">
      <div>
        <div class="eyebrow">STEP 1 · CONNECT</div>
        <div class="server" style="margin-top:12px">
          <label class="field"><span class="lab">Server IPv4</span><input class="input" data-bind="host" value="${esc(S.host)}" ${S.tcp ? "disabled" : ""}></label>
          <label class="field"><span class="lab">Port</span><input class="input" data-bind="port" value="${esc(S.port)}" ${S.tcp ? "disabled" : ""}></label>
          ${S.tcp ? `<div class="state"><span class="pulse"></span>CONNECTED · ${ms(S.connectMs)}</div>` : `<button class="btn primary" data-act="connect" ${S.bridge ? "" : "disabled"}>CONNECT</button>`}
        </div>
        ${S.tcp ? `<div class="hint" style="margin-top:8px">Local socket <b>${esc(S.local)}</b> · <button class="btn link" data-act="disconnect">disconnect</button></div>` : `<div class="hint" style="margin-top:8px">Opens a TCP connection from the bridge to the C server. Every frame below travels over it.</div>`}
      </div>
      <div style="opacity:${S.tcp ? 1 : .4};pointer-events:${S.tcp ? "auto" : "none"};display:flex;flex-direction:column;gap:14px">
        <div>
          <div class="eyebrow" style="margin-top:10px">STEP 2 · ${login ? "SIGN IN" : "REGISTER"}</div>
          <div class="tabs" style="margin-top:10px"><span class="${login ? "on" : ""}" data-act="tab" data-tab="login">SIGN IN</span><span class="${login ? "" : "on"}" data-act="tab" data-tab="register">REGISTER</span></div>
        </div>
        ${S.tcp ? noticeHtml() : ""}
        <label class="field"><span class="lab">Username</span><input class="input" data-bind="auth.username" value="${esc(S.auth.username)}" autocomplete="off" placeholder="3–20 characters"></label>
        <label class="field"><span class="lab">Password</span><input class="input" type="password" data-bind="auth.password" value="${esc(S.auth.password)}" placeholder="6–32 characters, no spaces" data-enter="${login ? "login" : "register"}"></label>
        <div class="hint">${login ? "An unknown user and a wrong password give the same message. After 5 failures the server makes you wait 30 seconds." : "Register creates a BUYER account. Managers and admins are created by an admin."}<br>This build stores passwords as plain text in <code>users.json</code> on the server.</div>
        <div class="actions"><span class="hint">${login ? "No account? Use <b>Register</b>." : "Already registered? Use <b>Sign in</b>."}</span>
          <button class="stamp blue" data-act="${login ? "login" : "register"}">${login ? "SIGN IN" : "REGISTER"}<small>${login ? "LOGIN" : "REGISTER"}</small></button></div>
      </div>
      ${S.tcp ? "" : noticeHtml()}
    </div>
  </div>`;
}

const ART = [
  ["width:92px;height:92px;border-radius:50%;background:var(--blue);left:22px;top:26px", "left:0;right:0;bottom:0;height:24px;background:var(--yellow);mix-blend-mode:multiply"],
  ["width:60px;height:60px;background:var(--red);left:14px;top:14px;transform:rotate(10deg)", "width:66px;height:66px;border-radius:50%;border:10px solid var(--ink);right:-16px;bottom:-16px"],
  ["width:104px;height:52px;background:var(--yellow);left:0;top:0", "width:56px;height:56px;border-radius:50%;background:var(--blue);left:24px;top:36px;mix-blend-mode:multiply"],
  ["width:0;height:0;border-left:52px solid transparent;border-right:52px solid transparent;border-bottom:84px solid var(--red);left:0;top:12px", "width:30px;height:30px;border-radius:50%;background:var(--ink);right:12px;top:10px"],
];
const art = id => `<div class="art">${ART[(id - 1) % ART.length].map(s => `<i style="${s}"></i>`).join("")}</div>`;
const hm = s => +s.slice(11, 13) * 60 + +s.slice(14, 16);
const endTime = (start, dur) => { const m = hm(start) + dur; return `${pad(Math.floor(m / 60) % 24)}:${pad(m % 60)}`; };

function viewBrowse() {
  const B = S.browse, F = B.filters;
  const movies = B.movies ? `<div class="movies">${B.movies.length ? B.movies.map(m => `
      <div class="movie ${B.movieId === m.id ? "hit" : ""}" data-act="movie" data-id="${m.id}">${art(m.id)}
        <div class="info"><div class="tag">MOVIE #${m.id} · SHOW TIMES →</div><h3>${esc(m.title)}</h3><div class="g">${esc(m.genre)} · ${m.duration} min</div></div></div>`).join("")
      : `<div class="blank" style="grid-column:1/-1">No movies found for "${esc(B.query)}".</div>`}</div>` : "";
  const rows = B.showings.map((s, i) => {
    const dur = S.movies.get(s.movie_id)?.duration;
    return `<div class="prow"><div class="time">${s.starts_at.slice(11)}<small>${dur ? "ends " + endTime(s.starts_at, dur) : s.starts_at.slice(0, 10)}</small></div>
      <div class="film"><b>${esc(s.title)}</b><span>showing #${s.id} · ${esc(s.genre)}</span></div>
      <div class="where">${esc(s.cinema)} · ${esc(s.theater)}<span>${esc(s.location)}</span></div>
      <div class="day">${s.starts_at.slice(0, 10)}</div>
      <button class="btn go" data-act="pickShowing" data-i="${i}">SEATS →</button></div>`;
  }).join("");
  return `
    <div class="title-row" style="margin-top:0">
      <div><div class="eyebrow">BROWSE · ${B.mode === "browse" ? "BROWSE_MOVIES" : "GET_SHOWINGS"}</div><h1 class="display md" style="margin-top:8px">${esc(B.title)}</h1></div>
      <div class="meta">Signed in as <b>${esc(S.user)}</b><br><span class="when">${B.showings.length} SHOWING${B.showings.length === 1 ? "" : "S"} LISTED</span></div>
    </div>
    <div style="margin-top:14px">${noticeHtml()}</div>
    <div class="search"><input class="input" data-bind="browse.query" value="${esc(B.query)}" placeholder="Search movie titles, for example ocean" data-enter="search"><button class="btn ink" data-act="search">SEARCH</button></div>
    <div class="filters">
      <label class="field"><span class="lab">Genre</span><input class="input sm" data-bind="browse.filters.genre" value="${esc(F.genre)}" placeholder="any" data-enter="applyFilters"></label>
      <label class="field"><span class="lab">Location</span><input class="input sm" data-bind="browse.filters.location" value="${esc(F.location)}" placeholder="Hanoi, Da Nang" data-enter="applyFilters"></label>
      <label class="field"><span class="lab">Date</span><input class="input sm" type="date" data-bind="browse.filters.date" value="${esc(F.date)}"></label>
      <label class="field"><span class="lab">Time</span><input class="input sm" type="time" data-bind="browse.filters.time" value="${esc(F.time)}"></label>
      <button class="btn primary" style="height:34px" data-act="applyFilters">FILTER</button>
      <button class="btn" style="height:34px" data-act="clearFilters">CLEAR</button>
    </div>
    ${movies}
    ${B.showings.length ? `<div class="prog"><div class="hd lab"><span>Starts</span><span>Film</span><span>Cinema · room</span><span>Date</span><span></span></div>${rows}</div>` : `<div class="blank">No showings match. Clear the filters or ask a manager to publish some.</div>`}
    <div class="foot"><span>Server pages by id with after_id, up to 30 rows or 3600 B per page</span>${B.next ? `<button class="btn" data-act="more">LOAD MORE · after_id ${B.next}</button>` : `<span>end of list</span>`}</div>`;
}

function viewSeats() {
  const T = S.seats, s = T.showing;
  if (!s) return `<div class="eyebrow">SELECT SEATS</div><div class="blank">Pick a showing in <button class="btn link" data-act="go" data-view="browse">Browse</button> first.</div>`;
  const movie = S.movies.get(s.movie_id), snap = T.snapshot;
  const starts = snap ? snap.starts_at : s.starts_at;
  let grid = "";
  if (T.rows) {
    grid = `<div class="sgrid" style="grid-template-columns:28px repeat(${T.cols}, minmax(40px, 54px))"><span></span>`;
    for (let c = 1; c <= T.cols; c++) grid += `<span class="colh">${c}</span>`;
    for (let r = 0; r < T.rows; r++) {
      const L = String.fromCharCode(65 + r);
      grid += `<span class="rowh">${L}</span>`;
      for (let c = 1; c <= T.cols; c++) {
        const id = L + c, booked = T.booked.includes(id);
        grid += `<div class="seat ${booked ? "booked" : ""} ${T.sel.includes(id) ? "sel" : ""} ${T.lost === id ? "lost" : ""}" ${booked ? "" : `data-act="seat" data-seat="${id}"`}>${id}</div>`;
      }
    }
    grid += "</div>";
  }
  const next = { id: S.nextId, action: "BOOK_TICKETS", data: { showing_id: s.id, seats: T.sel, expected_showing: snap || {} } };
  return `
    <div class="eyebrow">SELECT SEATS · SHOWING #${s.id}</div>
    <div class="title-row"><h1 class="display">${esc(s.title)}</h1>
      <div class="meta"><b>${esc(s.genre)}</b>${movie ? ` · ${movie.duration} min` : ""}<br>${esc(s.cinema)} · ${esc(s.theater)} · ${esc(s.location)}<br><span class="when">${starts}${snap ? ` · THEATER #${snap.theater_id}` : ""}</span></div></div>
    <div style="margin-top:16px">${noticeHtml()}</div>
    <div class="hall">
      <div class="screen"><svg viewBox="0 0 580 30" preserveAspectRatio="none"><path d="M4 26 Q290 -6 576 26" fill="none" stroke="#181715" stroke-width="2"/></svg><span>SCREEN</span></div>
      ${grid || `<div class="muted mono">Loading seat map…</div>`}
      <div class="legend"><span><i></i>OPEN</span><span><i class="s"></i>SELECTED${T.sel.length ? " · " + T.sel.join(" ") : ""}</span><span><i class="b"></i>BOOKED · ${T.booked.length}</span><span>${T.rows}×${T.cols}</span></div>
    </div>
    <div class="stub">
      <div class="body">
        <div><div class="lab">${T.booking ? "Booking confirmed" : "Seats · up to 10"}</div><div class="big">${T.booking ? "#" + T.booking : (T.sel.length ? T.sel.join(", ") : "—")}</div></div>
        <div class="facts">${esc(s.theater)} · ${esc(s.location)}<br><b>${starts.slice(0, 10)}</b> · <b>${starts.slice(11)}</b></div>
        <div class="facts">expected_showing<br><b>${snap ? `theater ${snap.theater_id} · ${snap.starts_at.slice(11)}` : "—"}</b></div>
        <button class="btn" data-act="refreshSeats" style="height:34px;font-size:11px">REFRESH MAP</button>
      </div>
      <div class="tear">${T.booking && !T.sel.length ? `<div class="done">BOOKED ✓</div>` : `<button class="stamp" data-act="book" ${T.sel.length && snap ? "" : "disabled"}>BOOK ${T.sel.length || ""} SEAT${T.sel.length === 1 ? "" : "S"}<small>BOOK_TICKETS · ${frameBytes(next)} B</small></button>`}</div>
    </div>`;
}

function viewTickets() {
  const K = S.tickets, live = K.items.filter(b => b.status === "CONFIRMED").length;
  const rows = K.items.map(b => {
    const off = b.status === "CANCELLED", asking = K.confirm === b.id;
    const action = off ? "" : asking
      ? `<button class="btn danger" data-act="cancelTicket" data-id="${b.id}" ${K.busy ? "disabled" : ""}>YES, CANCEL</button><button class="btn" data-act="keepTicket" ${K.busy ? "disabled" : ""}>KEEP</button>`
      : `<button class="btn" data-act="askCancel" data-id="${b.id}">CANCEL</button>`;
    return `<div class="trow ${off ? "off" : ""} ${asking ? "asking" : ""}">
      <div class="id">#${b.id}</div>
      <div><b>${esc(b.title)}</b><span>showing #${b.showing_id}</span><span>booked ${esc(b.created_at.slice(0, 16))} UTC</span></div>
      <div>${esc(b.cinema)}<span>${esc(b.theater)} · ${esc(b.location)}</span></div>
      <div class="when">${esc(b.starts_at.slice(11))}<span>${esc(b.starts_at.slice(0, 10))}</span></div>
      <div class="sts">${b.seats.map(x => `<i>${esc(x)}</i>`).join("")}</div>
      <div class="st">${esc(b.status)}</div>
      <div class="do">${action}</div></div>`;
  }).join("");
  const list = !K.loaded ? `<div class="blank">Loading your bookings…</div>`
    : rows ? `<div class="tickets"><div class="hd lab"><span>Booking</span><span>Film</span><span>Cinema · room</span><span>Starts</span><span>Seats</span><span>Status</span><span></span></div>${rows}</div>`
    : `<div class="blank">No bookings yet. Pick a showing in <button class="btn link" data-act="go" data-view="browse">Browse</button>.</div>`;
  return `
    <div class="title-row" style="margin-top:0">
      <div><div class="eyebrow">MY TICKETS · LIST_BOOKINGS</div><h1 class="display md" style="margin-top:8px">Booking history</h1></div>
      <div class="meta">Only bookings of <b>${esc(S.user)}</b><br><span class="when">${live} CONFIRMED · ${K.items.length - live} CANCELLED</span></div>
    </div>
    <div style="margin-top:14px">${noticeHtml()}</div>
    ${list}
    <div class="foot"><span>Cancelling frees every seat in the booking. The row stays in the history.</span><button class="btn" data-act="reloadTickets">RELOAD</button></div>`;
}

function viewSchedule() {
  const C = S.sched;
  if (!C.loaded) return `<div class="eyebrow">SCHEDULE</div><div class="blank">Loading rooms and showings…</div>`;
  const dates = [...new Set(C.showings.map(s => s.starts_at.slice(0, 10)))].sort();
  const day = C.showings.filter(s => s.starts_at.slice(0, 10) === C.date);
  const ghosts = C.ghosts.filter(g => g.starts_at.slice(0, 10) === C.date);
  const durOf = id => S.movies.get(id)?.duration || 120;
  const spans = [...day.map(s => [hm(s.starts_at), hm(s.starts_at) + durOf(s.movie_id)]), ...ghosts.map(g => [hm(g.starts_at), hm(g.starts_at) + g.duration])];
  let from = spans.length ? Math.floor(Math.min(...spans.map(x => x[0])) / 60) * 60 : 17 * 60;
  let to = spans.length ? Math.ceil(Math.max(...spans.map(x => x[1])) / 60) * 60 : 23 * 60;
  if (to - from < 360) { to = Math.min(from + 360, 26 * 60); from = Math.max(0, to - 360); }
  const span = to - from, pos = m => ((m - from) / span * 100) + "%";
  const hours = []; for (let h = from; h <= to; h += 60) hours.push(h);
  const laneOf = s => C.theaters.find(t => t.cinema === s.cinema && t.theater === s.theater)?.id;
  const lanes = C.theaters.map(t => {
    const mine = day.filter(s => laneOf(s) === t.id), gh = ghosts.filter(g => g.theater_id === t.id);
    const blocks = mine.map(s => {
      const st = hm(s.starts_at), d = durOf(s.movie_id), lock = C.locked.has(s.id);
      return `<div class="blk ${C.edit?.id === s.id ? "on" : ""} ${lock ? "lock" : ""}" data-act="edit" data-id="${s.id}"${lock ? ' title="Refused earlier: it had confirmed bookings. RELOAD clears this mark."' : ""} style="left:${pos(st)};width:calc(${d / span * 100}% - 3px)"><b>${esc(s.title)}</b><span>#${s.id} · ${s.starts_at.slice(11)}–${endTime(s.starts_at, d)}${lock ? " · locked" : ""}${S.movies.get(s.movie_id) ? "" : " · length ?"}</span></div>`;
    }).join("");
    const gblocks = gh.map(g => `<div class="blk ghost" style="left:${pos(hm(g.starts_at))};width:calc(${g.duration / span * 100}% - 3px)"><b>${g.starts_at.slice(11)} ${esc(g.title)}</b><span>${esc(g.code)}</span></div>`).join("");
    return `<div class="lane ${gh.length ? "tall" : ""}"><div class="name"><b>${esc(t.cinema)} · ${esc(t.theater)}</b><span>#${t.id} · ${esc(t.location)} · ${t.rows}×${t.columns}</span>${gh.length ? `<span style="color:var(--red)">↳ rejected request</span>` : ""}</div>
      <div class="track">${hours.map(h => `<div class="hr" style="left:${pos(h)}"></div>`).join("")}${blocks}${gblocks}</div></div>`;
  }).join("");
  const movieOpts = [...S.movies.values()].map(m => `<option value="${m.id}" ${C.movieId === m.id ? "selected" : ""}>#${m.id} ${esc(m.title)} · ${m.duration} min</option>`).join("");
  const roomOpts = sel => C.theaters.map(t => `<option value="${t.id}" ${+sel === t.id ? "selected" : ""}>#${t.id} ${esc(t.cinema)} · ${esc(t.theater)}</option>`).join("");
  const publish = { id: S.nextId, action: "ADD_SHOWING", data: { movie_id: C.movieId, slots: C.slots.map(x => ({ theater_id: +x.theater_id, starts_at: x.starts_at })) } };
  const mf = C.form, movieReq = { id: S.nextId, action: "ADD_MOVIE", data: { duration: +mf.duration || 0, title: mf.title, genre: mf.genre, description: mf.description } };
  const ed = C.edit;
  const editCard = ed ? `<div class="card">
      <div class="ch"><b>EDIT SHOWING #${ed.id}</b><button class="btn link" data-act="cancelEdit">close</button></div>
      <div class="cb">
        <div class="hint">${esc(ed.title)} · now ${esc(ed.cinema)} · ${esc(ed.theater)} · ${ed.starts_at}</div>
        <label class="field"><span class="lab">Room</span><select class="input sm" data-bind="sched.edit.theater_id">${roomOpts(ed.theater_id)}</select></label>
        <label class="field"><span class="lab">Starts at (YYYY-MM-DD HH:MM)</span><input class="input sm" data-bind="sched.edit.new_start" value="${esc(ed.new_start)}"></label>
        <div class="row-end"><span class="hint">Refused if the showing has confirmed bookings or overlaps.</span><button class="btn primary" data-act="update">UPDATE_SHOWING</button></div>
      </div></div>` : "";
  return `
    <div class="title-row" style="margin-top:0">
      <div><div class="eyebrow">SCHEDULE · ${C.date || "NO SHOWINGS YET"}</div><h1 class="display md" style="margin-top:8px">Rooms &amp; showtimes</h1></div>
      <div class="meta">Overlap is checked per room using film length<br><span class="when">${C.theaters.length} ROOMS · ${day.length} SHOWINGS THIS DAY · ${C.showings.length} TOTAL</span></div>
    </div>
    <div style="margin-top:14px">${noticeHtml()}</div>
    <div class="dates">${dates.map(d => `<span class="chip ${d === C.date ? "on" : ""}" data-act="date" data-date="${d}">${d}</span>`).join("")}
      <input class="input sm" type="date" style="width:170px" value="${esc(C.date)}" data-change="pickDate"><button class="btn" style="height:34px;font-size:11px" data-act="reloadSchedule">RELOAD</button></div>
    <div class="tl">
      <div class="axis"><span class="lab" style="align-self:center">Room</span><div class="ticks">${hours.map(h => `<span style="left:${pos(h)}">${pad(Math.floor(h / 60) % 24)}:00</span>`).join("")}</div></div>
      ${lanes}
    </div>
    <div class="cols">
      ${editCard || `<div class="card">
        <div class="ch"><b>PUBLISH SHOWINGS</b><span class="lab">one request · all or nothing</span></div>
        <div class="cb">
          <div class="find"><input class="input sm" data-bind="sched.find" value="${esc(C.find)}" placeholder="Find a movie by title" data-enter="findMovie"><button class="btn" style="height:34px;font-size:11px" data-act="findMovie">FIND</button></div>
          <select class="input sm" data-bind="sched.movieId" data-num="1">${movieOpts ? `<option value="0">Choose a movie</option>` + movieOpts : `<option value="0">Find or add a movie first</option>`}</select>
          ${C.slots.map((x, i) => `<div class="slot"><span class="lab">${pad(i + 1)}</span><select class="input sm" data-bind="sched.slots.${i}.theater_id">${roomOpts(x.theater_id)}</select><input class="input sm" data-bind="sched.slots.${i}.starts_at" value="${esc(x.starts_at)}"><button class="rm" data-act="rmSlot" data-i="${i}">×</button></div>`).join("")}
          <div class="row-end"><button class="chip add" data-act="addSlot" ${C.slots.length >= 10 ? "disabled" : ""}>+ add slot</button>
            <button class="stamp" style="font-size:18px;padding:9px 16px" data-act="publish" ${C.movieId && C.slots.length ? "" : "disabled"}>PUBLISH ${C.slots.length} SLOT${C.slots.length === 1 ? "" : "S"}<small>ADD_SHOWING · ${frameBytes(publish)} B</small></button></div>
        </div></div>`}
      <div class="card">
        <div class="ch"><b>ADD MOVIE</b><span class="lab">ADD_MOVIE</span></div>
        <div class="cb">
          <div class="two"><input class="input sm" data-bind="sched.form.title" value="${esc(mf.title)}" placeholder="Title" data-live="movie"><input class="input sm" data-bind="sched.form.duration" value="${esc(mf.duration)}" placeholder="min" data-live="movie"></div>
          <input class="input sm" data-bind="sched.form.genre" value="${esc(mf.genre)}" placeholder="Genre" data-live="movie">
          <textarea class="input" data-bind="sched.form.description" placeholder="Description" data-live="movie">${esc(mf.description)}</textarea>
          <div class="cnt"><span>frame</span><div class="track2"><i id="mvbar" style="width:${frameBytes(movieReq) / MAX_FRAME * 100}%"></i></div><span id="mvsize">${frameBytes(movieReq)} / ${MAX_FRAME} B</span></div>
          <div class="row-end"><span class="hint">Duration 1–500 minutes.</span><button class="btn ink" data-act="addMovie">ADD MOVIE</button></div>
        </div>
      </div>
    </div>`;
}

function viewAdmin() {
  const A = S.admin;
  const seg = (key, val) => `<div class="seg">${["BUYER", "MANAGER", "ADMIN"].map(r => `<span class="${val === r ? "on" : ""}" data-act="seg" data-key="${key}" data-val="${r}">${r}</span>`).join("")}</div>`;
  const rows = [...A.ledger.values()].sort((a, b) => a.id - b.id).map(u => `
    <div class="r"><span class="id">#${u.id}</span><span>${esc(u.username || "—")}</span><span><span class="role ${u.role}">${u.role}</span></span><span class="src">${esc(u.src.join(" → "))}</span><span class="me">${u.id === S.userId ? "YOU" : ""}</span></div>`).join("");
  return `
    <div class="title-row" style="margin-top:0">
      <div><div class="eyebrow">ADMIN · ACCOUNTS</div><h1 class="display md" style="margin-top:8px">Accounts &amp; roles</h1></div>
      <div class="meta">Roles are re-read from <code>users.json</code> on <b>every request</b>,<br>so a change applies to that user's next frame.</div>
    </div>
    <div style="margin-top:16px">${noticeHtml()}</div>
    <div class="acols">
      <div class="card"><div class="ch"><b>CREATE ACCOUNT</b><span class="lab">CREATE_USER</span></div>
        <div class="cb">
          <label class="field"><span class="lab">Username</span><input class="input" data-bind="admin.username" value="${esc(A.username)}" autocomplete="off"></label>
          <label class="field"><span class="lab">Password</span><input class="input" type="password" data-bind="admin.password" value="${esc(A.password)}" autocomplete="new-password"></label>
          ${seg("role", A.role)}
          <div class="end"><span class="hint">Stored as plain text on the server.</span><button class="btn ink" data-act="createUser">CREATE</button></div>
        </div></div>
      <div class="card"><div class="ch"><b>CHANGE ROLE</b><span class="lab">SET_ROLE</span></div>
        <div class="cb">
          <label class="field"><span class="lab">User id</span><input class="input" data-bind="admin.userId" value="${esc(A.userId)}" placeholder="for example 2" data-enter="setRole"></label>
          <label class="field"><span class="lab">New role</span>${seg("newRole", A.newRole)}</label>
          <div class="end"><span class="hint">The last admin cannot be demoted.</span><button class="stamp" style="font-size:18px;padding:9px 16px" data-act="setRole">APPLY ROLE<small>SET_ROLE</small></button></div>
        </div></div>
    </div>
    <div class="ledger">
      <div class="hd lab"><span>Id</span><span>Username</span><span>Role</span><span>Seen in</span><span></span></div>
      ${rows || `<div class="blank">No accounts seen yet.</div>`}
      <div class="note">The protocol has no list-users action, so this ledger shows accounts seen in this session's replies.</div>
    </div>
    <div class="title-row">
      <div><div class="eyebrow">ADMIN · VENUES</div><h1 class="display md" style="margin-top:8px">Cinemas &amp; theaters</h1></div>
      <div class="meta">A new install has no rooms.<br>Managers can only schedule into rooms an admin created.</div>
    </div>
    <div class="acols">
      <div class="card"><div class="ch"><b>ADD CINEMA</b><span class="lab">ADD_CINEMA</span></div>
        <div class="cb">
          <label class="field"><span class="lab">Name</span><input class="input" data-bind="admin.cName" value="${esc(A.cName)}" placeholder="Cinema Hanoi" autocomplete="off"></label>
          <label class="field"><span class="lab">Location</span><input class="input" data-bind="admin.cLoc" value="${esc(A.cLoc)}" placeholder="Hanoi" data-enter="addCinema" autocomplete="off"></label>
          <div class="end"><span class="hint">Name 1–100, location 1–30 characters.</span><button class="btn ink" data-act="addCinema">ADD CINEMA</button></div>
        </div></div>
      <div class="card"><div class="ch"><b>ADD THEATER</b><span class="lab">ADD_THEATER</span></div>
        <div class="cb">
          <label class="field"><span class="lab">Cinema</span><select class="input" data-bind="admin.tCinema"><option value="">choose a cinema</option>${A.cinemas.map(c => `<option value="${c.id}" ${+A.tCinema === c.id ? "selected" : ""}>#${c.id} ${esc(c.name)} · ${esc(c.location)}</option>`).join("")}</select></label>
          <label class="field"><span class="lab">Room name</span><input class="input" data-bind="admin.tName" value="${esc(A.tName)}" placeholder="Room 1" autocomplete="off"></label>
          <div class="two" style="grid-template-columns:1fr 1fr"><label class="field"><span class="lab">Rows</span><input class="input" data-bind="admin.tRows" value="${esc(A.tRows)}" placeholder="1–26"></label>
          <label class="field"><span class="lab">Columns</span><input class="input" data-bind="admin.tCols" value="${esc(A.tCols)}" placeholder="1–20" data-enter="addTheater"></label></div>
          <div class="end"><span class="hint">Seats are labelled A1… by row and column.</span><button class="btn ink" data-act="addTheater">ADD THEATER</button></div>
        </div></div>
    </div>
    <div class="ledger venues">
      <div class="hd lab"><span>Id</span><span>Cinema</span><span>Room</span><span>Location</span><span>Seats</span></div>
      ${A.theaters.map(t => `<div class="r"><span class="id">#${t.id}</span><span>${esc(t.cinema)}</span><span>${esc(t.theater)}</span><span>${esc(t.location)}</span><span>${t.rows}×${t.columns}</span></div>`).join("") || `<div class="blank">No theaters yet.</div>`}
      <div class="note">${A.cinemas.length} cinema${A.cinemas.length === 1 ? "" : "s"} · ${A.theaters.length} theater${A.theaters.length === 1 ? "" : "s"} · from LIST_CINEMAS and LIST_THEATERS</div>
    </div>`;
}

async function loadVenues() {
  const A = S.admin;
  const ci = await pages("LIST_CINEMAS", {}, "cinemas");
  if (!ok(ci.res)) { fail(ci.res); return render(); }
  const th = await pages("LIST_THEATERS", {}, "theaters");
  if (!ok(th.res)) { fail(th.res); return render(); }
  A.cinemas = ci.items; A.theaters = th.items;
  if (!A.tCinema && A.cinemas.length) A.tCinema = String(A.cinemas[0].id);
  render();
}

let lastNotice = null;

function render() {
  renderTop();
  const v = $("#view");
  // A new notice sits at the top of the view, so bring it into sight instead of keeping the old scroll.
  const fresh = S.notice && S.notice !== lastNotice;
  lastNotice = S.notice;
  const scroll = fresh ? 0 : v.scrollTop;
  v.innerHTML = S.view === "connect" ? viewConnect() : S.view === "browse" ? viewBrowse() : S.view === "seats" ? viewSeats()
    : S.view === "tickets" ? viewTickets() : S.view === "schedule" ? viewSchedule() : viewAdmin();
  v.scrollTop = scroll;
  renderInspector();
}

/* ---------------- Actions ---------------- */

function resetUser() {
  Object.assign(S, { user: "", userId: 0, role: "GUEST" });
  S.seats = { showing: null, rows: 0, cols: 0, booked: [], snapshot: null, sel: [], lost: "", booking: 0 };
  S.browse.movies = null; S.browse.showings = []; S.browse.next = null;
  S.tickets = { items: [], loaded: false, confirm: 0, busy: false };
  S.sched.loaded = false; S.sched.edit = null; S.sched.ghosts = []; S.sched.locked.clear();
}

async function go(view) {
  S.view = view; S.notice = null;
  render();
  if (view === "browse" && !S.browse.showings.length) await loadBrowse();
  if (view === "seats" && S.seats.showing) await loadSeats();
  if (view === "tickets") await loadTickets();
  if (view === "schedule") await loadSchedule();
  if (view === "admin") await loadVenues();
}

async function loadBrowse(more = false) {
  const B = S.browse, data = {};
  for (const [k, v] of Object.entries(B.filters)) if (v.trim()) data[k] = v.trim();
  if (more) data.after_id = B.next;
  const res = await request("BROWSE_MOVIES", data);
  if (!ok(res)) { fail(res); return render(); }
  B.mode = "browse"; B.movieId = 0;
  B.showings = (more ? B.showings.concat(res.data.showings) : res.data.showings).slice().sort((a, b) => a.starts_at.localeCompare(b.starts_at) || a.id - b.id);
  B.next = res.data.next_after_id || null;
  B.title = Object.keys(data).filter(k => k !== "after_id").length ? "Filtered showings" : "All showings";
  render();
}

async function loadSeats() {
  const T = S.seats;
  const res = await request("GET_SEATS", { showing_id: T.showing.id });
  if (!ok(res)) { fail(res); return render(); }
  const [rows, cols] = res.data.layout.split("x").map(Number);
  Object.assign(T, { rows, cols, booked: res.data.booked, snapshot: res.data.showing });
  T.sel = T.sel.filter(x => !T.booked.includes(x));
  render();
}

async function loadTickets() {
  const K = S.tickets;
  const { res, items } = await pages("LIST_BOOKINGS", {}, "bookings");
  if (K !== S.tickets) return;  // Signed out while the pages were loading.
  if (!ok(res)) { fail(res); return render(); }
  Object.assign(K, { items: items.reverse(), loaded: true, confirm: 0 });
  render();
}

async function loadSchedule() {
  const C = S.sched;
  const th = await pages("LIST_THEATERS", {}, "theaters");
  if (!ok(th.res)) { fail(th.res); return render(); }
  const sh = await pages("BROWSE_MOVIES", {}, "showings");
  if (!ok(sh.res)) { fail(sh.res); return render(); }
  C.theaters = th.items; C.showings = sh.items;
  const unknown = new Map();
  for (const s of C.showings) if (!S.movies.has(s.movie_id)) unknown.set(s.movie_id, s.title);
  for (const [id, title] of unknown) {
    const res = await request("SEARCH_MOVIES", { title });
    if (ok(res)) for (const m of res.data.movies) S.movies.set(m.id, m);
  }
  const dates = [...new Set(C.showings.map(s => s.starts_at.slice(0, 10)))].sort();
  if (!C.date || !dates.includes(C.date)) C.date = dates[0] || new Date().toISOString().slice(0, 10);
  if (!C.slots.length) C.slots = [{ theater_id: C.theaters[0]?.id || 1, starts_at: C.date + " 18:00" }];
  C.loaded = true;
  render();
}

const actions = {
  dismiss() { S.notice = null; render(); },
  pick(d) { const f = S.frames[+d.i]; S.selected = f; S.pinned = f !== S.frames.at(-1); S.rawDir = f.req ? "req" : "res"; renderInspector(); },
  dir(d) { S.rawDir = d.dir; renderInspector(); },
  reveal() { S.reveal = !S.reveal; renderInspector(); },
  go(d) { go(d.view); },
  tab(d) { S.authTab = d.tab; S.notice = null; render(); },
  connect() { S.notice = null; localStorage.setItem("cineline.host", S.host.trim()); localStorage.setItem("cineline.port", String(S.port).trim()); S.ws.send(JSON.stringify({ op: "connect", host: S.host.trim(), port: +S.port })); },
  disconnect() { S.ws.send(JSON.stringify({ op: "close" })); },

  async login() {
    const res = await request("LOGIN", { username: S.auth.username, password: S.auth.password });
    if (!ok(res)) { fail(res); return render(); }
    Object.assign(S, { user: S.auth.username, userId: res.data.user_id, role: res.data.role });
    S.auth.password = "";
    S.admin.ledger.set(res.data.user_id, { id: res.data.user_id, username: S.user, role: res.data.role, src: [`LOGIN no.${pad(res.id)}`] });
    go({ BUYER: "browse", MANAGER: "schedule", ADMIN: "admin" }[S.role]);
  },
  async register() {
    const res = await request("REGISTER", { username: S.auth.username, password: S.auth.password });
    if (!ok(res)) { fail(res); return render(); }
    S.authTab = "login";
    done("REGISTERED", `Account created as user #${res.data.user_id}. Sign in with the same password.`);
    render();
  },
  async logout() {
    const res = await request("LOGOUT", {});
    if (!ok(res)) { fail(res); return render(); }
    resetUser(); S.view = "connect"; S.authTab = "login";
    done("SIGNED OUT", "The session is a guest again. The TCP connection stays open.");
    render();
  },

  async search() {
    const B = S.browse;
    const res = await request("SEARCH_MOVIES", { title: B.query.trim() });
    if (!ok(res)) { fail(res); return render(); }
    B.movies = res.data.movies;
    for (const m of B.movies) S.movies.set(m.id, m);
    S.notice = null;
    render();
  },
  async movie(d) {
    const B = S.browse, id = +d.id;
    const res = await request("GET_SHOWINGS", { movie_id: id });
    if (!ok(res)) { fail(res); return render(); }
    Object.assign(B, { mode: "movie", movieId: id, showings: res.data.showings.slice().sort((a, b) => a.starts_at.localeCompare(b.starts_at)), next: null, title: "Showings · " + (S.movies.get(id)?.title || res.data.showings[0]?.title || "movie #" + id) });
    render();
  },
  applyFilters() { S.notice = null; loadBrowse(); },
  clearFilters() { S.browse.filters = { genre: "", location: "", date: "", time: "" }; S.browse.movies = null; loadBrowse(); },
  more() { loadBrowse(true); },
  pickShowing(d) {
    S.seats = { showing: S.browse.showings[+d.i], rows: 0, cols: 0, booked: [], snapshot: null, sel: [], lost: "", booking: 0 };
    S.view = "seats"; S.notice = null; render(); loadSeats();
  },

  seat(d) {
    const T = S.seats, id = d.seat;
    T.booking = 0; T.lost = "";
    if (T.sel.includes(id)) T.sel = T.sel.filter(x => x !== id);
    else if (T.sel.length >= 10) S.notice = { kind: "info", code: "LIMIT", text: "One booking holds at most 10 seats." };
    else T.sel.push(id);
    render();
  },
  refreshSeats() { S.notice = null; loadSeats(); },
  async book() {
    const T = S.seats;
    const res = await request("BOOK_TICKETS", { showing_id: T.showing.id, seats: T.sel, expected_showing: T.snapshot });
    if (ok(res)) {
      done("BOOKED", `Booking #${res.data.booking_id} confirmed for ${T.sel.join(", ")}.`);
      Object.assign(S.notice, { action: "openTickets", actionText: "my tickets" });
      T.booking = res.data.booking_id; T.sel = []; T.lost = "";
    } else {
      fail(res);
      if (res.error.code === "SEAT_UNAVAILABLE") { T.lost = (res.error.message.match(/Seat (\w+)/) || [])[1] || ""; S.notice.text += " No seats were held."; }
      if (res.error.code === "SHOWING_CHANGED") { T.sel = []; Object.assign(S.notice, { action: "refreshSeats", actionText: "reload seat map" }); render(); return; }
    }
    await loadSeats();
  },

  openTickets() { go("tickets"); },
  reloadTickets() { S.notice = null; loadTickets(); },
  askCancel(d) { S.tickets.confirm = +d.id; render(); },
  keepTicket() { S.tickets.confirm = 0; render(); },
  async cancelTicket(d) {
    const K = S.tickets, id = +d.id, b = K.items.find(x => x.id === id);
    if (K.busy) return;
    K.busy = true; render();
    const res = await request("CANCEL_BOOKING", { booking_id: id });
    K.busy = false; K.confirm = 0;
    if (K !== S.tickets) return;
    if (!ok(res)) { fail(res); return render(); }
    if (S.seats.booking === id) S.seats.booking = 0;
    done("CANCELLED", `Booking #${id} cancelled. Seats ${b.seats.join(", ")} are open again.`);
    await loadTickets();
  },

  date(d) { S.sched.date = d.date; S.sched.edit = null; render(); },
  reloadSchedule() { S.notice = null; S.sched.locked.clear(); loadSchedule(); },
  edit(d) {
    const s = S.sched.showings.find(x => x.id === +d.id);
    const t = S.sched.theaters.find(x => x.cinema === s.cinema && x.theater === s.theater);
    S.sched.edit = { ...s, theater_id: t?.id || 1, new_start: s.starts_at };
    render();
  },
  cancelEdit() { S.sched.edit = null; render(); },
  async update() {
    const C = S.sched, e = C.edit, data = { showing_id: e.id };
    const cur = C.theaters.find(x => x.cinema === e.cinema && x.theater === e.theater)?.id;
    if (+e.theater_id !== cur) data.theater_id = +e.theater_id;
    if (e.new_start.trim() !== e.starts_at) data.starts_at = e.new_start.trim();
    if (!data.theater_id && !data.starts_at) {
      S.notice = { kind: "info", code: "NO CHANGE", text: "Pick another room or start time before sending UPDATE_SHOWING." };
      return render();
    }
    const res = await request("UPDATE_SHOWING", data);
    C.ghosts = [];
    if (ok(res)) { done("UPDATED", `Showing #${e.id} now in room #${res.data.showing.theater_id} at ${res.data.showing.starts_at}.`); C.locked.delete(e.id); C.edit = null; C.date = res.data.showing.starts_at.slice(0, 10); return loadSchedule(); }
    fail(res);
    if (res.error.code === "SHOWING_HAS_BOOKINGS") C.locked.add(e.id);
    if (res.error.code === "SHOWING_CONFLICT") C.ghosts = [{ theater_id: +e.theater_id, starts_at: e.new_start.trim(), duration: S.movies.get(e.movie_id)?.duration || 120, title: e.title, code: "SHOWING_CONFLICT" }];
    render();
  },
  addSlot() { const C = S.sched; C.slots.push({ theater_id: C.theaters[0]?.id || 1, starts_at: (C.date || "2030-01-01") + " 18:00" }); render(); },
  rmSlot(d) { S.sched.slots.splice(+d.i, 1); render(); },
  async findMovie() {
    const C = S.sched;
    const res = await request("SEARCH_MOVIES", { title: C.find.trim() });
    if (!ok(res)) { fail(res); return render(); }
    for (const m of res.data.movies) S.movies.set(m.id, m);
    if (res.data.movies[0]) C.movieId = res.data.movies[0].id;
    S.notice = res.data.movies.length ? null : { kind: "info", code: "NO MATCH", text: `No movie title contains "${C.find}".` };
    render();
  },
  async publish() {
    const C = S.sched;
    const slots = C.slots.map(x => ({ theater_id: +x.theater_id, starts_at: x.starts_at.trim() }));
    const res = await request("ADD_SHOWING", { movie_id: C.movieId, slots });
    C.ghosts = [];
    if (ok(res)) { done("PUBLISHED", `Created showings #${res.data.showing_ids.join(" #")}.`); C.date = slots[0].starts_at.slice(0, 10); return loadSchedule(); }
    fail(res);
    if (res.error.code === "SHOWING_CONFLICT") {
      const m = S.movies.get(C.movieId);
      C.ghosts = slots.map(x => ({ ...x, duration: m?.duration || 120, title: m?.title || "", code: "SHOWING_CONFLICT" }));
      if (slots[0]) C.date = slots[0].starts_at.slice(0, 10);
    }
    render();
  },
  async addMovie() {
    const C = S.sched, f = C.form;
    const res = await request("ADD_MOVIE", { duration: +f.duration || 0, title: f.title.trim(), genre: f.genre.trim(), description: f.description.trim() });
    if (!ok(res)) { fail(res); return render(); }
    S.movies.set(res.data.movie_id, { id: res.data.movie_id, title: f.title.trim(), genre: f.genre.trim(), duration: +f.duration });
    C.movieId = res.data.movie_id;
    done("MOVIE ADDED", `Created movie #${res.data.movie_id}. It is selected in Publish showings.`);
    C.form = { title: "", genre: "", duration: "", description: "" };
    render();
  },

  seg(d) { S.admin[d.key] = d.val; render(); },
  async createUser() {
    const A = S.admin;
    const res = await request("CREATE_USER", { username: A.username, password: A.password, role: A.role });
    if (!ok(res)) { fail(res); return render(); }
    A.ledger.set(res.data.user_id, { id: res.data.user_id, username: A.username, role: A.role, src: [`CREATE_USER no.${pad(res.id)}`] });
    done("CREATED", `User #${res.data.user_id} (${A.username}) is a ${A.role}.`);
    A.username = ""; A.password = "";
    render();
  },
  async addCinema() {
    const A = S.admin;
    const res = await request("ADD_CINEMA", { name: A.cName, location: A.cLoc });
    if (!ok(res)) { fail(res); return render(); }
    done("CINEMA ADDED", `Created cinema #${res.data.cinema_id} (${A.cName}, ${A.cLoc}).`);
    A.cName = ""; A.cLoc = ""; A.tCinema = String(res.data.cinema_id);
    return loadVenues();
  },
  async addTheater() {
    const A = S.admin;
    const res = await request("ADD_THEATER", { cinema_id: +A.tCinema || 0, name: A.tName, rows: +A.tRows || 0, columns: +A.tCols || 0 });
    if (!ok(res)) { fail(res); return render(); }
    done("THEATER ADDED", `Created theater #${res.data.theater_id} (${A.tName}, ${A.tRows}×${A.tCols}).`);
    A.tName = ""; A.tRows = ""; A.tCols = "";
    return loadVenues();
  },
  async setRole() {
    const A = S.admin;
    const res = await request("SET_ROLE", { user_id: +A.userId || 0, new_role: A.newRole });
    if (!ok(res)) { fail(res); return render(); }
    const u = A.ledger.get(res.data.user_id) || { id: res.data.user_id, username: "", src: [] };
    u.role = res.data.role; u.src.push(`SET_ROLE no.${pad(res.id)}`);
    A.ledger.set(u.id, u);
    done("ROLE CHANGED", `User #${res.data.user_id} is now ${res.data.role}.`);
    render();
  },
};

/* ---------------- Events ---------------- */

function setPath(path, value) {
  const keys = path.split("."), last = keys.pop();
  let o = S;
  for (const k of keys) o = o[k];
  o[last] = value;
}

document.addEventListener("click", e => {
  const el = e.target.closest("[data-act]");
  if (!el || el.disabled) return;
  const fn = actions[el.dataset.act];
  if (fn) { e.preventDefault(); fn(el.dataset, el); }
});
document.addEventListener("input", e => {
  const el = e.target;
  if (!el.dataset.bind) return;
  setPath(el.dataset.bind, el.dataset.num ? +el.value : el.value);
  if (el.dataset.live === "movie") {
    const f = S.sched.form, n = frameBytes({ id: S.nextId, action: "ADD_MOVIE", data: { duration: +f.duration || 0, title: f.title, genre: f.genre, description: f.description } });
    $("#mvsize").textContent = `${n} / ${MAX_FRAME} B`;
    $("#mvbar").style.width = (n / MAX_FRAME * 100) + "%";
  }
  if (el.tagName === "SELECT") render();
});
document.addEventListener("change", e => {
  if (e.target.dataset.change === "pickDate") { S.sched.date = e.target.value; S.sched.edit = null; render(); }
});
document.addEventListener("keydown", e => {
  if (e.key === "Enter" && e.target.dataset.enter) { e.preventDefault(); actions[e.target.dataset.enter](); }
});

setInterval(() => {
  if (!S.tcp) return;
  const idle = $("#idle");
  if (idle && S.lastSend) idle.textContent = fmtLeft(Math.max(0, IDLE_LIMIT_MS - (Date.now() - S.lastSend)));
  const up = $("#uptime"), s = Math.floor((Date.now() - S.openedAt) / 1000);
  if (up) up.textContent = `${pad(Math.floor(s / 3600))}:${pad(Math.floor(s / 60) % 60)}:${pad(s % 60)}`;
}, 1000);

render();
openBridge();
