// Shared top bar and Network Inspector. Frame sizes are computed from the JSON itself:
// UTF-8 bytes of the compact JSON plus the trailing LF, the same rule the server enforces.
(function () {
  const enc = new TextEncoder();
  const json = o => JSON.stringify(o);
  const size = o => enc.encode(json(o)).length + 1;
  const esc = s => s.replace(/&/g, "&amp;").replace(/</g, "&lt;");
  const pct = n => Math.max(n / 4096 * 100, 0.6).toFixed(1) + "%";
  const kb = n => n >= 1024 ? (n / 1024).toFixed(1) + "<small>KB</small>" : n + "<small>B</small>";

  const PAGES = [["login.html", "Connect"], ["browse.html", "Browse"], ["seats.html", "Seats"],
                 ["schedule.html", "Schedule"], ["admin.html", "Admin"]];
  const NAV = { GUEST: [], BUYER: [["browse.html", "BROWSE"], ["seats.html", "SEATS"]],
                MANAGER: [["schedule.html", "SCHEDULE"], ["#", "MOVIES"], ["#", "THEATERS"]],
                ADMIN: [["admin.html", "ACCOUNTS"]] };

  function label(res) {
    if (res.status === "ERROR") return ["ERROR", res.error.code];
    return ["OK", ""];
  }

  function highlight(o, masked) {
    let s = esc(json(o));
    if (masked) s = s.replace(/("password":")([^"]*)(")/g, (_, a, b, c) => a + "\u0000".repeat(b.length) + c);
    s = s.replace(/"([a-z_]+)":/g, '"<span class="k">$1</span>":');
    return s.replace(/\u0000+/g, m => '<span class="m">' + "•".repeat(m.length) + "</span>");
  }

  window.renderShell = function (cfg) {
    const here = location.pathname.split("/").pop();
    document.body.insertAdjacentHTML("afterbegin",
      `<div class="caption"><span>CINELINE · SOFT BAUHAUS · ${cfg.screen}</span><span>${PAGES.map(([h, t]) =>
        `<a href="${h}" class="${h === here ? "on" : ""}">${t}</a>`).join("")}</span></div>`);
    const nav = (NAV[cfg.role] || []).map(([h, t]) => `<a href="${h}" class="${h === here ? "on" : ""}">${t}</a>`).join("");
    document.querySelector(".board").insertAdjacentHTML("afterbegin", `
      <header class="top">
        <div class="logo"><i></i>CINELINE</div>
        <nav class="nav">${nav}</nav>
        <div class="spacer"></div>
        <div class="conn"><span class="pulse"></span>127.0.0.1:43636 <span style="opacity:.5">·</span> connected <span class="num">${cfg.connected}</span></div>
        <div class="kv">last RTT <b class="num">${cfg.lastRtt}</b></div>
        <div class="user ${cfg.role === "GUEST" ? "guest" : ""}">${cfg.role === "GUEST" ? "not signed in" : cfg.user + " · " + cfg.role}</div>
      </header>`);
  };

  window.renderInspector = function (el, cfg) {
    const all = [...(cfg.earlier || []), ...cfg.frames];
    const up = all.reduce((n, f) => n + size(f.req), 0), down = all.reduce((n, f) => n + size(f.res), 0);
    const errors = all.filter(f => f.res.status === "ERROR").length;
    const avg = all.reduce((n, f) => n + f.rtt, 0) / all.length;
    const earlier = cfg.earlier && cfg.earlier.length ? `
      <div class="earlier">
        <div class="hd"><span>EARLIER · NO. ${String(cfg.earlier[0].req.id).padStart(2, "0")}–${String(cfg.earlier.at(-1).req.id).padStart(2, "0")}</span><span>↑ req · ↓ res · RTT</span></div>
        ${cfg.earlier.map(f => `<div class="erow ${f.res.status === "ERROR" ? "e" : ""}"><span>${String(f.req.id).padStart(2, "0")}</span><span>${f.res.status === "ERROR" ? f.res.error.code : f.req.action}</span><span>${size(f.req)} B</span><span>${size(f.res)} B</span><span>${f.rtt} ms</span></div>`).join("")}
      </div>` : "";
    const frames = cfg.frames.map(f => {
      const [st, code] = label(f.res), err = st === "ERROR";
      return `<div class="tk ${err ? "err" : ""} ${f.on ? "on" : ""}">
        <div class="no">NO.<b>${String(f.req.id).padStart(2, "0")}</b></div>
        <div class="rows">
          <div class="fr"><span>↑</span><span class="t">${f.t[0]}</span><span class="a">${f.req.action}</span><span class="sz">${size(f.req)} B<span class="bar"><i style="width:${pct(size(f.req))}"></i></span></span></div>
          <div class="fr"><span>↓</span><span class="t">${f.t[1]}</span><span class="a ${err ? "r" : ""}">${err ? "ERROR" : (f.okLabel || "OK")}</span><span class="sz">${size(f.res)} B<span class="bar"><i style="width:${pct(size(f.res))}"></i></span></span></div>
          <div class="rtt"><span>${err ? code + (f.note ? " · " + f.note : "") : (f.note || "round trip")}</span><b>${f.rtt} ms</b></div>
        </div></div>`;
    }).join("");
    const sel = cfg.frames.find(f => f.on) || cfg.frames.at(-1);
    const rawObj = cfg.rawDir === "↓" ? sel.res : sel.req;
    const masked = json(rawObj).includes('"password"');
    el.innerHTML = `
      <div class="ins-head"><h2>NETWORK INSPECTOR</h2><span class="proto">TCP · JSON Lines · ≤ 4096 B</span></div>
      <div class="stats">
        <div class="stat"><div class="k">Sent</div><div class="v">${all.length}<small>frames</small></div></div>
        <div class="stat"><div class="k">Received</div><div class="v">${all.length}<small>frames</small></div></div>
        <div class="stat"><div class="k">Traffic</div><div class="v">${kb(up + down)}</div></div>
        <div class="stat"><div class="k">Avg RTT</div><div class="v">${avg < 10 ? avg.toFixed(1) : Math.round(avg)}<small>ms</small></div></div>
        <div class="stat err"><div class="k">Errors</div><div class="v">${errors}</div></div>
        <div class="stat idle"><div class="k">Idle timeout</div><div class="v">${cfg.idle}</div></div>
      </div>
      ${earlier}
      <div class="frames">${cfg.event ? `<div class="evt"><span>${cfg.event[0]}</span><b>${cfg.event[1]}</b></div>` : ""}${frames}</div>
      <div class="raw">
        <div class="hd"><span>RAW FRAME · ${cfg.rawDir || "↑"} NO. ${String(sel.req.id).padStart(2, "0")}</span><span>${masked ? '<span class="mask">PASSWORD MASKED · </span>' : ""}<span class="num">${size(rawObj)} / 4096 B</span></span></div>
        <div class="receipt ${size(rawObj) > 300 ? "clip" : ""}">${highlight(rawObj, masked)}<span class="lf">↵ LF</span></div>${size(rawObj) > 300 ? `<div class="more">scroll for the full frame · ${size(rawObj)} B on the wire</div>` : ""}
        <div class="bytes"><span>0</span><div class="track"><i style="width:${pct(size(rawObj))}"></i></div><span>4096 B limit</span></div>
      </div>
      <div class="sock">
        <div>CLIENT<b>127.0.0.1:${cfg.port}</b>↑ ${up >= 1024 ? (up / 1024).toFixed(1) + " KB" : up + " B"} sent</div>
        <div class="mid">TCP<i></i>ESTABLISHED</div>
        <div class="r">SERVER<b>127.0.0.1:43636</b>fd ${cfg.fd} · ↓ ${down >= 1024 ? (down / 1024).toFixed(1) + " KB" : down + " B"}</div>
      </div>`;
  };
  window.frameSize = size;
})();
