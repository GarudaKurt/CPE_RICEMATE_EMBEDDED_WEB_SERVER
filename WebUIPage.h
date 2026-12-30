#ifndef RICE_MATE_WEB_UI_PAGE_H
#define RICE_MATE_WEB_UI_PAGE_H

#include <Arduino.h>

// Every asset is embedded in flash. No external fonts, scripts, or images.
static const char RICE_MATE_PAGE[] PROGMEM = R"RICEMATE(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#224e38">
<link rel="icon" href="data:,">
<title>RICE MATE · Smart Rice Vending</title>
<style>
:root{color-scheme:light;--green:#224e38;--ink:#193b2b;--muted:#667469;--cream:#f5f7ee;--line:#d9e0d1;--mint:#afe09b}
*{box-sizing:border-box}body{margin:0;background:#fbfcf9;color:var(--ink);font:15px/1.5 system-ui,-apple-system,"Segoe UI",sans-serif}button,input{font:inherit}button{touch-action:manipulation}button{min-height:44px;cursor:pointer;border:1px solid var(--line);border-radius:12px;background:white;color:var(--green);font-weight:600;padding:10px 18px}button:disabled{cursor:default;color:#8b918b;background:#f2f3f0;border-color:#e7eae2}button:focus-visible,input:focus-visible{outline:3px solid #7cb367;outline-offset:3px}[hidden]{display:none!important}.shell{max-width:900px;margin:auto;min-height:100vh;padding:24px;background:var(--cream);border-inline:1px solid #e8ecdf}.brand{text-align:center;margin:0 0 26px}.brand .icon{width:36px;height:36px;color:#6e9b7c}.brand h1{font-size:25px;letter-spacing:.04em;font-weight:650;margin:2px 0}.brand p{margin:0;color:var(--muted);font-size:13px}.icon{width:21px;height:21px;fill:none;stroke:currentColor;stroke-width:1.6;stroke-linecap:round;stroke-linejoin:round;vertical-align:middle}.summary{background:var(--green);color:white;border-radius:19px;padding:24px}.metrics{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:18px;padding-bottom:24px}.metric{display:flex;flex-direction:column}.metric .icon{color:#b4cdbb;margin-bottom:9px}.metric h2{flex:1;font-size:13px;font-weight:450;color:#e2eddf;margin:0 0 6px}.metric p{font-size:clamp(20px,3.5vw,30px);font-weight:650;line-height:1.25;margin:0;overflow-wrap:anywhere;font-variant-numeric:tabular-nums}.progress-area{border-top:1px solid #ffffff26;padding-top:20px}.progress-label,.status-row{display:flex;justify-content:space-between;align-items:center;gap:12px;font-size:12px}.progress-label strong{font-variant-numeric:tabular-nums}.track{height:9px;border-radius:10px;background:#ffffff30;overflow:hidden;margin:12px 0 14px}.fill{height:100%;width:0;background:var(--mint);border-radius:10px;transition:width .3s ease}.status-row{font-size:13px;color:#e6efe2}.status-row #status{text-align:right}.steps{display:grid;grid-template-columns:repeat(3,1fr);gap:12px;background:#e7eddc;border-radius:14px;padding:18px 10px;margin:14px 0 22px;text-align:center}.step .icon{color:#34734b}.step small{display:block;font-size:11px;color:#41784b;margin:6px 0 3px;letter-spacing:.04em}.step p{font-size:12px;color:#23362a;margin:0}.rice-heading{text-align:center;font-size:19px;font-weight:600;margin:0 0 14px}.rice-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:14px}.rice-card{border:1px solid var(--line);border-radius:16px;overflow:hidden;background:white;transition:border-color .15s}.rice-card.selected{border-color:#4d8159;box-shadow:0 0 0 1px #4d815933}.rice-art{display:block;width:100%;height:auto;aspect-ratio:1.35;background:#e7dfcc}.rice-card:nth-child(2) .rice-art{background:#d0b593}.rice-card:nth-child(3) .rice-art{background:#bca683}.rice-details{text-align:center;padding:15px 10px 10px}.rice-details h3{font-size:16px;color:#202b23;margin:0 0 4px;font-weight:600}.rice-details p{font-size:13px;color:#72776e;margin:0 0 12px}.rice-details button{width:100%;min-height:44px;font-size:13px;border-radius:30px}.rice-card.selected button{background:#edf3e7;border-color:#dce7d6;color:var(--green)}.rice-card.selected button:disabled{background:#f0f1ee;color:#8b918b;border-color:#f0f1ee}.connection{border-radius:10px;background:#fff2d8;color:#72501e;padding:12px 14px;font-size:13px;margin:14px 0 0}.error{color:#973a2d;background:#fbece6;border-radius:10px;padding:12px 14px;font-size:13px;margin:14px 0 0}.footer{text-align:center;border-top:1px solid var(--line);margin-top:24px;padding:18px 0 0;color:#798372;font-size:11px}.footer p{margin:4px 0}.svg-defs{position:absolute;width:0;height:0;overflow:hidden}
.hardware-link{display:flex;align-items:center;gap:12px;padding:16px 18px;margin-top:22px;background:#e8eddc;border:1px solid var(--line);border-radius:14px;font-size:13px}.hardware-link p{margin:2px 0 0;font-size:12px;color:var(--muted)}.link-dot{width:11px;height:11px;flex-shrink:0;border-radius:50%;background:#929b8c}.hardware-link.connected .link-dot{background:#498350}.hardware-link.error .link-dot{background:#ba5c3b}.reading-state{margin-left:auto;text-align:right;font-size:12px;color:var(--muted)}
@media(max-width:480px){.shell{padding:16px 12px}.brand{margin-bottom:20px}.summary{padding:18px 14px}.metrics{gap:8px;padding-bottom:20px}.metric h2{font-size:11px}.metric p{font-size:clamp(14px,4.7vw,24px)}.rice-grid{gap:8px}.rice-details{padding:12px 6px 7px}.rice-details h3{font-size:14px}.rice-details button{padding:8px 4px}.steps{gap:5px}.step p{font-size:10px}.status-row{font-size:11px}.rice-heading{font-size:17px}}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
</style>
</head>
<body>
<svg class="svg-defs" aria-hidden="true" xmlns="http://www.w3.org/2000/svg"><defs>
<symbol id="grain" viewBox="0 0 24 24"><path d="M4 21 20 3M8 17C2 15 4 10 8 12c3 1 3 4 0 5Zm4-5c-5-2-4-7 0-5 3 1 3 4 0 5Zm4-5c-3-3 0-7 3-5 2 2 1 4-3 5Zm-5 10c2 5 7 3 5-1-1-3-4-2-5 1Zm5-5c2 5 7 3 5-1-1-3-4-2-5 1Z"/></symbol>
<symbol id="wallet" viewBox="0 0 24 24"><path d="M19 8V5H5a2 2 0 0 0-2 2v12a2 2 0 0 0 2 2h14V8H5a1 1 0 0 1 0-3M19 12h-5v5h5"/><path d="M16 14.5h.1"/></symbol>
<symbol id="scale" viewBox="0 0 24 24"><path d="M12 3v18M8 21h8M4 7l16-2M5 7l-3 7h6L5 7Zm14-2-3 7h6l-3-7Z"/></symbol>
<symbol id="bill" viewBox="0 0 24 24"><rect x="2" y="5" width="20" height="14" rx="2"/><circle cx="12" cy="12" r="3"/><path d="M5 12h1m12 0h1"/></symbol>
<symbol id="hand" viewBox="0 0 24 24"><path d="M8 12V5a1.5 1.5 0 0 1 3 0v6-7a1.5 1.5 0 0 1 3 0v7-5a1.5 1.5 0 0 1 3 0v6-2a1.5 1.5 0 0 1 3 0v6c0 5-3 7-7 7-3 0-4-1-6-4l-3-5c-1-2 1-3 2-2l2 2Z"/></symbol>
<pattern id="rice-pattern" width="32" height="30" patternUnits="userSpaceOnUse"><rect width="32" height="30" fill="#ece0bb"/><g fill="#fff5d8" stroke="#d7c899" stroke-width=".55"><ellipse cx="5" cy="6" rx="2.4" ry="7" transform="rotate(35 5 6)"/><ellipse cx="19" cy="4" rx="2.5" ry="7" transform="rotate(-42 19 4)"/><ellipse cx="13" cy="19" rx="2.5" ry="7" transform="rotate(22 13 19)"/><ellipse cx="28" cy="19" rx="2.4" ry="7" transform="rotate(-28 28 19)"/><ellipse cx="1" cy="27" rx="2.4" ry="7" transform="rotate(62 1 27)"/></g></pattern>
<radialGradient id="bowl"><stop stop-color="#b77b43"/><stop offset=".82" stop-color="#80502c"/><stop offset="1" stop-color="#50341f"/></radialGradient>
<radialGradient id="rice-light"><stop stop-color="#fff" stop-opacity=".22"/><stop offset="1" stop-color="#5e3b1f" stop-opacity=".18"/></radialGradient>
<symbol id="rice-bowl" viewBox="0 0 300 220"><ellipse cx="153" cy="177" rx="122" ry="30" fill="#54371e" opacity=".16"/><ellipse cx="150" cy="112" rx="125" ry="98" fill="url(#bowl)"/><ellipse cx="150" cy="102" rx="113" ry="86" fill="url(#rice-pattern)"/><ellipse cx="150" cy="102" rx="113" ry="86" fill="url(#rice-light)"/><ellipse cx="150" cy="102" rx="117" ry="90" fill="none" stroke="#c38c56" stroke-width="3" opacity=".7"/></symbol>
</defs></svg>
<main class="shell">
<header class="brand"><svg class="icon" aria-hidden="true"><use href="#grain"/></svg><h1>RICE MATE</h1><p>Smart Rice Vending Machine</p></header>
<section class="summary" aria-label="Your transaction">
  <div class="metrics">
    <div class="metric"><svg class="icon" aria-hidden="true"><use href="#wallet"/></svg><h2>Credits</h2><p id="credits">—</p></div>
    <div class="metric"><svg class="icon" aria-hidden="true"><use href="#grain"/></svg><h2>Equivalent Rice Weight</h2><p id="target">—</p></div>
    <div class="metric"><svg class="icon" aria-hidden="true"><use href="#scale"/></svg><h2>Current Grams</h2><p id="grams">—</p></div>
  </div>
  <div class="progress-area">
    <div class="progress-label"><span id="progress-label">Dispensing progress</span><strong id="percent">—</strong></div>
    <div id="progress" class="track" role="progressbar" aria-labelledby="progress-label" aria-valuemin="0" aria-valuemax="100" aria-valuenow="0"><div id="fill" class="fill"></div></div>
    <div class="status-row"><span>Selected rice: <span id="selected-name">Ganador</span></span><span id="status" role="status">Connecting…</span></div>
  </div>
</section>
<div id="connection" class="connection" role="status" hidden>Connection lost. Reconnecting… Displayed readings may be out of date.</div>
<div id="error" class="error" role="alert" hidden></div>
<section class="steps" aria-label="How to use RICE MATE">
  <div class="step"><svg class="icon" aria-hidden="true"><use href="#bill"/></svg><small>STEP 1</small><p>Insert Bills</p></div>
  <div class="step"><svg class="icon" aria-hidden="true"><use href="#grain"/></svg><small>STEP 2</small><p>Select Rice</p></div>
  <div class="step"><svg class="icon" aria-hidden="true"><use href="#hand"/></svg><small>STEP 3</small><p>Press Dispense Button</p></div>
</section>
<section aria-labelledby="rice-heading"><h2 id="rice-heading" class="rice-heading">Select Your Rice</h2>
<div class="rice-grid">
  <article class="rice-card" id="rice-0"><svg class="rice-art" role="img" aria-label="Bowl of Sakura rice"><use href="#rice-bowl"/></svg><div class="rice-details"><h3>Sakura</h3><p>₱50/kg</p><button type="button" data-rice="0" aria-label="Select Sakura rice" aria-pressed="false" disabled>Select</button></div></article>
  <article class="rice-card selected" id="rice-1"><svg class="rice-art" role="img" aria-label="Bowl of Ganador rice"><use href="#rice-bowl" transform="translate(5 3) scale(.97)"/></svg><div class="rice-details"><h3>Ganador</h3><p>₱55/kg</p><button type="button" data-rice="1" aria-label="Select Ganador rice" aria-pressed="true" disabled>Selected</button></div></article>
  <article class="rice-card" id="rice-2"><svg class="rice-art" role="img" aria-label="Bowl of Ivory rice"><use href="#rice-bowl" transform="translate(-9 -5) scale(1.06)"/></svg><div class="rice-details"><h3>Ivory</h3><p>₱60/kg</p><button type="button" data-rice="2" aria-label="Select Ivory rice" aria-pressed="false" disabled>Select</button></div></article>
</div></section>
<section id="hardware-link" class="hardware-link" aria-label="Arduino communication">
  <span class="link-dot" aria-hidden="true"></span>
  <div><strong id="arduino-status" role="status">Arduino Disconnected</strong><p>UART Communication</p></div>
  <span id="reading-state" class="reading-state">Waiting for readings</span>
</section>
<div id="sensor-warning" class="connection" role="status">Waiting for actual Arduino readings.</div>
<footer class="footer"><p>RICE MATE · Smart Rice Vending System</p></footer>
</main>
<script>
(() => {
  'use strict';
  const $ = id => document.getElementById(id);
  const riceButtons = [...document.querySelectorAll('[data-rice]')];
  let state = null, connected = false, pending = false, pollRequest = null;
  const targetWeight = grams => grams < 1000 ? grams + ' g' :
    (grams / 1000).toFixed(3).replace(/\.?0+$/, '') + ' kg';

  function controls() {
    const allowed = connected && !pending && state && state.riceSelectionAllowed;
    riceButtons.forEach(button => { button.disabled = !allowed; });
    if (!connected) $('reading-state').textContent = 'Readings stale';
  }

  function render(next) {
    state = next;
    $('credits').textContent = state.hasReadings ? '₱' + (state.creditsCentavos / 100).toFixed(2) : '—';
    $('target').textContent = state.hasReadings ? targetWeight(state.targetGrams) : '—';
    $('grams').textContent = state.hasWeight ? state.currentGrams + ' g' : '—';
    const progress = Number(state.progressPercent);
    $('percent').textContent = state.hasWeight ? progress.toFixed(1).replace(/\.0$/, '') + '%' : '—';
    $('fill').style.width = progress + '%';
    $('progress').setAttribute('aria-valuenow', progress);
    $('progress').setAttribute('aria-valuetext', state.hasWeight ? state.currentGrams + ' of ' + state.targetGrams + ' grams' : 'Waiting for Arduino data');
    $('selected-name').textContent = state.selectedRiceName;
    const status = state.readingsStale ? 'Waiting for live readings' :
      state.phase === 'complete' ? 'Target weight reached' :
      state.phase === 'measuring' ? 'Measuring rice…' :
      state.creditsCentavos ? 'Select rice · Ready' : 'Insert bills to begin';
    if ($('status').textContent !== status) $('status').textContent = status;
    riceButtons.forEach(button => {
      const selected = Number(button.dataset.rice) === state.selectedRice;
      $('rice-' + button.dataset.rice).classList.toggle('selected', selected);
      button.setAttribute('aria-pressed', String(selected));
      button.textContent = selected ? 'Selected' : 'Select';
    });
    $('arduino-status').textContent = state.communication === 'connected' ? 'Arduino Connected' :
      state.communication === 'error' ? 'Communication Error' : 'Arduino Disconnected';
    $('hardware-link').classList.toggle('connected', state.communication === 'connected');
    $('hardware-link').classList.toggle('error', state.communication === 'error');
    $('reading-state').textContent = !state.hasReadings ? 'Waiting for readings' : state.readingsStale ? 'Readings stale' : 'Live readings';
    $('sensor-warning').hidden = !state.readingsStale;
    $('sensor-warning').textContent = state.communication === 'error' ?
      'Communication error. Last valid readings are retained; selection is locked.' :
      state.communication === 'disconnected' ?
      'No recent valid Arduino data. Displayed readings may be stale; selection is locked.' :
      'Load cell not ready. Check Arduino calibration and tare before use.';
    controls();
  }

  async function request(path, data) {
    const abort = new AbortController();
    const timeout = setTimeout(() => abort.abort(), 3000);
    try {
      const response = await fetch(path, {
        method: data ? 'POST' : 'GET', cache: 'no-store', signal: abort.signal,
        ...(data ? { headers: {'Content-Type': 'application/x-www-form-urlencoded'}, body: new URLSearchParams(data).toString() } : {})
      });
      const result = await response.json();
      if (!response.ok) throw new Error(result.error || 'Request failed');
      connected = true;
      $('connection').hidden = true;
      return result;
    } catch (error) {
      if (error.name === 'AbortError' || error instanceof TypeError || error instanceof SyntaxError) {
        connected = false;
        $('connection').hidden = false;
      }
      throw error;
    } finally { clearTimeout(timeout); }
  }

  async function selectRice(rice) {
    if (pending || !connected || !state || !state.riceSelectionAllowed) return;
    pending = true;
    $('error').hidden = true;
    controls();
    try {
      if (pollRequest) await pollRequest;
      render(await request('/api/select', {rice}));
    } catch (error) {
      $('error').textContent = error.name === 'AbortError' ? 'Request timed out. Reconnecting to the machine…' : error.message;
      $('error').hidden = false;
    } finally { pending = false; controls(); }
  }
  riceButtons.forEach(button => button.addEventListener('click', () => selectRice(button.dataset.rice)));

  async function poll() {
    if (!pending) {
      pollRequest = (async () => {
        try { render(await request('/api/state')); }
        catch (_) { controls(); }
      })();
      await pollRequest;
      pollRequest = null;
    }
    setTimeout(poll, 200);
  }
  poll();
})();
</script>
</body>
</html>)RICEMATE";

#endif
