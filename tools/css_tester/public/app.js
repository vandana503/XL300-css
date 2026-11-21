"use strict";
// css tester page: drives the bench tester (JSON commands via POST /api/cmd) and shows what the CSS publishes.
const $ = (id) => document.getElementById(id);
const CHANNELS = ["SATCOM", "WIFI", "CELLULAR_4G", "RF_MESH", "ETHERNET", "ACOUSTIC_1", "ACOUSTIC_2"];

async function send(obj) {
  try {
    await fetch("/api/cmd", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(obj) });
  } catch (e) { /* the page keeps working when the server restarts */ }
}
const checked = (id) => $(id).checked;

// channel switches
const rows = $("ch-rows");
CHANNELS.forEach((c) => {
  rows.insertAdjacentHTML("beforeend", `<label class="checks"><input autocomplete="off" type="checkbox" id="ch-${c}" data-ch="${c}" checked> ${c} up</label>`);
});
rows.addEventListener("change", (ev) => {
  const c = ev.target;
  if (c.dataset && c.dataset.ch) send({ cmd: "sim", channel: c.dataset.ch, up: c.checked });
});
$("u-chan").innerHTML = CHANNELS.map((c) => `<option>${c}</option>`).join("");

// ---- controls
$("m-apply").onclick = () => send({ cmd: "mission", segment: +$("m-seg").value, discretion: $("m-disc").value, comm_expected: checked("m-exp"),
  valid: checked("m-valid"), feed: checked("m-feed") });
$("r-apply").onclick = () => send({ cmd: "sim", roc_answers: checked("r-ans"), roc_ack: checked("r-ack") });
$("u-send").onclick = () => send({ cmd: "sim", uplink: { text: $("u-text").value, priority: +$("u-prio").value, channel: $("u-chan").value, ack: true } });
$("s-send").onclick = () => { send({ cmd: "send", id: +$("s-id").value, priority: +$("s-prio").value, size: +$("s-size").value, ack: checked("s-ack") }); $("s-id").value = +$("s-id").value + 1; };
$("p-open").onclick = () => send({ cmd: "popup", duration_s: +$("p-dur").value });
$("p-close").onclick = () => send({ cmd: "popup", close: true });
$("pc-apply").onclick = () => send({ cmd: "pcs", safe_loiter: $("pc-loiter").value, loiter_s: +$("pc-delay").value, auto: checked("pc-auto"), surfaced: checked("pc-surf"),
  recovery_complete: checked("pc-done"), feed: checked("pc-feed") });
$("se-apply").onclick = () => send({ cmd: "ses", auto: checked("se-auto"), delay_s: +$("se-delay").value, feed: checked("se-feed") });
$("se-assert").onclick = () => send({ cmd: "ses", state: "ASSERTED", cause: $("se-cause").value });
$("se-release").onclick = () => send({ cmd: "ses", state: "NOT_ASSERTED" });
$("tm-apply").onclick = () => send({ cmd: "tms", auto: checked("tm-auto"), status_feed: checked("tm-status"), health_feed: checked("tm-health"), refuse: checked("tm-refuse") ? ["ABORT"] : [] });
// TMS message to the ROC: the message types are the files of tools/css_tester/messages/ ({class, acknowledged, report}); the class and the acknowledgement belong to the type.
// Selecting a type shows its file; Send reads the file again (so an edit on disk is used) unless the text was edited on the page.
let repTimer = null, repN = 0, dirty = false, lastUplinkId = 0;
async function loadList() {
  try {
    const list = await (await fetch("/api/messages", { cache: "no-store" })).json();
    $("r-type").innerHTML = list.map((m) => `<option value="${m.name}" title="${m.comment}">${m.class}${m.acknowledged ? " ack" : "    "}  ${m.name}  -  ${m.comment}</option>`).join("");
    if (list.length) await loadFile();
  } catch (e) { $("r-state").textContent = " cannot read the message files: " + e.message; }
}
async function readFile() {
  const r = await fetch("/api/messages/" + $("r-type").value, { cache: "no-store" });
  if (!r.ok) throw new Error("file " + $("r-type").value + ".json: " + r.status);
  return r.text();
}
async function loadFile() {
  try { $("r-json").value = await readFile(); dirty = false; $("r-state").textContent = ""; } catch (e) { $("r-state").textContent = " " + e.message; }
}
$("r-type").onchange = loadFile;
$("r-reload").onclick = loadFile;
$("r-json").oninput = () => { dirty = true; };
const fill = (v) => {  // placeholders of the files
  if (typeof v === "string") return v === "$NOW_US" ? Date.now() * 1000 : v === "$NOW_S" ? Math.floor(Date.now() / 1000) : v === "$UPLINK_ID" ? lastUplinkId : v;
  if (Array.isArray(v)) return v.map(fill);
  if (v && typeof v === "object") return Object.fromEntries(Object.entries(v).map(([k, x]) => [k, fill(x)]));
  return v;
};
async function sendMessage(vary) {
  let doc;
  try {
    const text = dirty ? $("r-json").value : await readFile();
    if (!dirty) $("r-json").value = text;
    doc = JSON.parse(text);
  } catch (e) { $("r-state").textContent = " " + e.message; return false; }
  const r = fill(doc.report || {});
  if (vary) {
    repN++;
    if (typeof r.lat === "number") r.lat = +(r.lat + 0.00005 * repN).toFixed(6);
    if (typeof r.lon === "number") r.lon = +(r.lon + 0.00005 * repN).toFixed(6);
    if (typeof r.depth === "number") r.depth = +(r.depth + 2 * Math.sin(repN / 5)).toFixed(2);
    if (typeof r.soc === "number") r.soc = Math.max(0, +(r.soc - 0.02 * repN).toFixed(2));
    if (typeof r.runtime_s === "number") r.runtime_s += repN;
  }
  const prio = Math.max(0, Math.min(3, parseInt(String(doc.class || "P1").replace("P", ""), 10)));
  send({ cmd: "tms", report: r, priority: prio, ack: !!doc.acknowledged });
  $("r-state").textContent = " sent " + (r.t || "?") + " P" + prio + (doc.acknowledged ? " ack" : "") + (repTimer ? " (repeating, " + repN + ")" : "");
  return true;
}
$("r-send").onclick = () => sendMessage(false);
$("r-start").onclick = async () => {
  if (repTimer) clearInterval(repTimer);
  repN = 0;
  if (!(await sendMessage(checked("r-move")))) return;
  repTimer = setInterval(() => sendMessage(checked("r-move")), Math.max(200, +$("r-period").value * 1000));
};
$("r-stop").onclick = () => { if (repTimer) clearInterval(repTimer); repTimer = null; $("r-state").textContent = " stopped"; };
loadList();
$("n-apply").onclick = () => send({ cmd: "nav", lat: +$("n-lat").value, lon: +$("n-lon").value, valid: checked("n-valid") });
$("t-fast").onclick = () => send({ cmd: "schedule", version: "bench-fast", t_hb_s: 5, t_ack_s: 2, t_fb_s: 4, t_loc_1_s: 20, t_loc_2_s: 60, t_safe_loiter_s: 30, t_emergency_repeat_s: 5, n_retry: 2 });
$("t-sad").onclick = () => send({ cmd: "schedule", version: "sad-" + Date.now() % 100000 });
$("t-bad").onclick = () => send({ cmd: "schedule", version: "bad-" + Date.now() % 100000, t_loc_1_s: 90, t_loc_2_s: 60 });

// ---- outputs
function setText(id, text) { const e = $(id); if (e) e.textContent = text; }
function esc(s) { return String(s).replace(/[&<>]/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;" })[c]); }
const flags = (a) => (a || []).map((v, i) => "P" + i + (v ? "+" : "-")).join(" ") || "-";
const clock = (t) => { const d = new Date(t * 1000), p = (n, w = 2) => String(n).padStart(w, "0");
  return p(d.getHours()) + ":" + p(d.getMinutes()) + ":" + p(d.getSeconds()) + "." + p(d.getMilliseconds(), 3); }; // local hh:mm:ss.mmm
function onState(s) {
  for (const u of s.uplinks || []) if (u.id > lastUplinkId) lastUplinkId = u.id; // for $UPLINK_ID of the messages
  const sup = s.supervision || {}, pm = s.permit || {}, act = s.active || {}, tr = s.trigger || {}, cf = s.confirm || {}, hl = s.health || {}, pl = s.pipeline || {};
  setText("c-tester", "tester running");
  $("c-css").textContent = s.css_alive ? "css publishing" : "css silent";
  $("c-css").className = "chip " + (s.css_alive ? "ok" : "bad");
  setText("c-stage", sup.stage || "stage ?");
  $("c-stage").className = "chip " + (sup.stage === "NOMINAL" ? "ok" : sup.stage === "LOC-T1" ? "warn" : "bad");
  // the mode of css follows the mission segment that css reads (from this tester or from another publisher of xl300/tms/mission_context); OM_1 and OM_13 give CM_1_HARBOUR
  const SEG = ["NONE", "OM_1 harbour", "OM_2 surface transit", "OM_3 submerged transit", "OM_4 endurance", "OM_5 passive sonar", "OM_6 SAS / MA-SSS", "OM_7 sprint", "OM_8 station keeping",
    "OM_9 pop-up", "OM_10 recovery", "OM_11 collision avoidance", "OM_12 emergency safe state", "OM_13 standby"];
  const mi = s.mission_in || {};
  setText("c-mode", (sup.mode || "mode ?") + (mi.segment !== undefined ? "  (segment " + (SEG[mi.segment] || mi.segment) + ")" : ""));
  const chs = (act.channels || []);
  setText("c-active", chs.length ? chs.join(" + ") : "no channel");
  $("c-active").className = "chip " + (chs.length ? "ok" : "warn");
  const ov = act.by_ses;
  $("c-ov").textContent = ov ? "SES override" : "no override";
  $("c-ov").className = "chip " + (ov ? "bad" : "ok");
  $("c-trig").textContent = tr.active ? "LOC_T3_TRIGGER #" + tr.id : "no trigger";
  $("c-trig").className = "chip " + (tr.active ? "bad" : "ok");

  setText("o-stage", `${sup.stage || "-"} / ${sup.cause || "-"}`);
  setText("o-mode", sup.mode || "-");
  setText("o-since", sup.since_contact_s === undefined ? "-" : `${sup.since_contact_s.toFixed(1)} s / ${sup.stage_elapsed_s.toFixed(1)} s`);
  setText("o-flags", `${sup.comm_expected} / ${sup.t3_sent} / ${sup.t3_ack}`);
  setText("o-tx", flags(pm.tx));
  setText("o-rx", `${flags(pm.rx)} / ${pm.writer || "-"}`);
  setText("o-q", `${(pl.depth || []).join(" ")} / ${(pl.bytes || []).join(" ")}`);
  setText("o-health", hl.summary ? `${hl.summary} (faults ${hl.faults})` : "-");
  setText("o-conf", cf.posture ? `#${cf.assertion_id} ${cf.posture}${cf.deviation ? " - " + cf.deviation : ""}` : "-");
  $("o-ch").innerHTML = CHANNELS.map((c) => {
    const k = (s.channels || {})[c] || {};
    return `<tr><td>${c}${k.mast ? " (fixed mast)" : ""}</td><td><span class="tag ${k.availability === "AVAILABLE" ? "OK" : k.availability === "DEGRADED" ? "DEGRADED" : "FAILED"}">${k.availability || "-"}</span></td><td>${k.powered === undefined ? "-" : k.powered}</td><td class="num">${k.quality === undefined ? "-" : k.quality.toFixed(2)}</td></tr>`;
  }).join("");
  setText("o-active", `active: ${chs.join(", ") || "none"} | packet size limit ${act.mtu ?? "-"} | selected by SES ${act.by_ses ?? "-"}`);
  const sc = s.schedules || {};
  setText("o-sched", Object.keys(sc).map((u) => `unit ${u}: ${sc[u].slots.map((x) => x.use[0] + x.ms).join(" ")} emission ${sc[u].emission ? "permitted" : "NO (receive only)"}`).join(" | ") || "-");
  $("o-atx").innerHTML = (s.acoustic_tx || []).slice().reverse().map((a) => `<div>${clock(a.t)} unit ${a.unit} ${a.bytes} bytes</div>`).join("") || "<div>none</div>";
  $("o-del").innerHTML = (s.deliveries || []).slice().reverse().map((d) => `<div class="${d.state === "FAILED" ? "bad" : d.state === "DELIVERED" ? "ok" : ""}">#${d.id} ${d.priority} ${d.state} ${d.channel} retry ${d.retry}</div>`).join("") || "<div>none</div>";
  $("o-up").innerHTML = (s.uplinks || []).slice().reverse().map((u) => `<div class="${u.authenticated ? "" : "bad"}">#${u.id} ${u.priority} ${u.channel} ${esc(u.cmd || "")} ${esc(u.text || "")}${u.authenticated ? "" : " (not authenticated)"}</div>`).join("") || "<div>none</div>";
  const evs = (s.events || []).map((e) => ({ t: e.t, cls: e.severity === "CRITICAL" ? "bad" : e.severity === "DEGRADED" ? "warn" : "", txt: `${esc(e.code)}${e.active ? "" : " (cleared)"} ${esc(e.text)}` }));
  const pw = (s.powers || []).map((p) => ({ t: p.t, cls: "", txt: `power ${p.on ? "ON" : "OFF"} ${p.channel} (${esc(p.reason)})` }));
  $("o-ev").innerHTML = evs.concat(pw).sort((a, b) => b.t - a.t).map((e) => `<div class="${e.cls}">${clock(e.t)} ${e.txt}</div>`).join("") || "<div>none</div>";
  $("cmds").innerHTML = (s.commands || []).slice().reverse().map((c) => `<div>${clock(c.t)} ${esc(c.what)}</div>`).join("") || "<div>none</div>";
  $("raw").textContent = JSON.stringify({ inputs: s.inputs, health: s.health }, null, 1);
}

const es = new EventSource("/events");
es.addEventListener("status", (ev) => {
  try {
    const st = JSON.parse(ev.data);
    if (st.tester !== "running") setText("c-tester", "tester " + st.tester);
  } catch (e) { /* partial line */ }
});
es.addEventListener("state", (ev) => {
  try { onState(JSON.parse(ev.data)); } catch (e) { /* partial line */ }
});
window.addEventListener("pageshow", (e) => { if (e.persisted) location.reload(); });
