'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');

// Execute the actual embedded script; no copy of its rendering logic.
const page = fs.readFileSync('WebUIPage.h', 'utf8');
const script = page.match(/<script>([\s\S]*?)<\/script>/)[1];
const ids = [...page.matchAll(/\bid="([^"]+)"/g)].map(match => match[1]);
class Element {
  constructor(id, dataset = {}) {
    this.id = id;
    this.dataset = dataset;
    this.textContent = '';
    this.hidden = false;
    this.disabled = false;
    this.checked = false;
    this.value = '0';
    this.style = {};
    this.attributes = {};
    this.listeners = {};
    this.classes = new Set();
    this.classList = {toggle: (name, on) => on ? this.classes.add(name) : this.classes.delete(name)};
  }
  setAttribute(name, value) { this.attributes[name] = String(value); }
  addEventListener(name, callback) { this.listeners[name] = callback; }
  dispatch(name) { return this.listeners[name](); }
}

const elements = Object.fromEntries(ids.map(id => [id, new Element(id)]));
const rice = [0, 1, 2].map(index => new Element('select-' + index, {rice: String(index)}));
const timers = new Map();
let timerId = 0;
let snapshot = {
  creditsCentavos: 0, targetGrams: 0, currentGrams: 0, progressPercent: 0,
  selectedRice: 1, selectedRiceName: 'Ganador', priceCentavosPerKg: 5500,
  phase: 'waiting', communication: 'disconnected', hasReadings: false, hasWeight: false,
  scaleReady: false, readingsStale: true, riceSelectionAllowed: false
};
const requests = [];
let nextFetch = null;
const response = value => ({ok: true, json: async () => structuredClone(value)});
const context = {
  document: {
    getElementById: id => elements[id],
    querySelectorAll: selector => selector === '[data-rice]' ? rice : []
  },
  URLSearchParams, AbortController, TypeError, SyntaxError,
  setTimeout: (callback, delay) => { const id = ++timerId; timers.set(id, {callback, delay}); return id; },
  clearTimeout: id => timers.delete(id),
  fetch: async (path, options) => {
    requests.push({path, ...options});
    if (nextFetch) { const fn = nextFetch; nextFetch = null; return fn(); }
    return response(snapshot);
  }
};
const settle = () => new Promise(resolve => setImmediate(resolve));
async function poll() {
  const timer = [...timers].find(([, value]) => value.delay === 200);
  assert.ok(timer, 'polling continues');
  timers.delete(timer[0]);
  await timer[1].callback();
  await settle();
}


(async () => {
  vm.runInNewContext(script, context);
  await settle();
  assert.equal(elements.grams.textContent, '—');
  assert.equal(elements.credits.textContent, '—');
  assert.equal(elements['arduino-status'].textContent, 'Arduino Disconnected');
  assert.ok(rice.every(button => button.disabled));
  Object.assign(snapshot, {hasReadings:true,hasWeight:true,scaleReady:true,communication:'connected',readingsStale:false,riceSelectionAllowed:true,phase:'ready'});
  await poll();
  assert.equal(elements.grams.textContent, '0 g');
  assert.equal(elements.target.textContent, '0 g');
  assert.equal(elements['arduino-status'].textContent, 'Arduino Connected');
  Object.assign(snapshot, {creditsCentavos:10000,targetGrams:2000,selectedRice:0,selectedRiceName:'Sakura'});
  await poll();
  assert.equal(elements.credits.textContent, '₱100.00');
  assert.equal(elements.target.textContent, '2 kg');
  assert.equal(rice[0].attributes['aria-pressed'], 'true');
  for (const [grams, percent] of [[0,0],[135,6.8],[500,25],[1000,50],[1500,75],[2000,100]]) {
    Object.assign(snapshot,{currentGrams:grams,progressPercent:percent,riceSelectionAllowed:grams===0,phase:grams>=2000?'complete':grams>0?'measuring':'ready'});
    await poll();
    assert.equal(elements.grams.textContent,grams+' g');
    assert.equal(elements.percent.textContent,percent+'%');
    assert.equal(elements.fill.style.width,percent+'%');
    assert.equal(elements.progress.attributes['aria-valuenow'],String(percent));
    assert.ok(rice.every(button=>button.disabled===(grams!==0)));
  }
  assert.match(elements.status.textContent,/Target weight reached/);
  await poll();
  assert.equal(elements.grams.textContent,'2000 g','no local completion reset');
  Object.assign(snapshot,{communication:'disconnected',readingsStale:true,riceSelectionAllowed:false});
  await poll();
  assert.equal(elements['arduino-status'].textContent,'Arduino Disconnected');
  assert.equal(elements.grams.textContent,'2000 g');
  assert.equal(elements.credits.textContent,'₱100.00');
  assert.equal(elements['reading-state'].textContent,'Readings stale');
  assert.equal(elements['sensor-warning'].hidden,false);
  assert.ok(rice.every(button=>button.disabled));
  snapshot.communication='error';
  await poll();
  assert.equal(elements['arduino-status'].textContent,'Communication Error');
  assert.equal(elements.grams.textContent,'2000 g');
  Object.assign(snapshot,{communication:'connected',readingsStale:false,riceSelectionAllowed:true,currentGrams:0,targetGrams:900,progressPercent:0,phase:'ready'});
  await poll();
  assert.equal(elements.target.textContent,'900 g');
  snapshot.targetGrams=1000;
  await poll();
  assert.equal(elements.target.textContent,'1 kg');
  snapshot.scaleReady=false;
  snapshot.readingsStale=true;
  snapshot.riceSelectionAllowed=false;
  await poll();
  assert.match(elements['sensor-warning'].textContent,/Load cell not ready/);
  assert.ok(rice.every(button=>button.disabled));
  Object.assign(snapshot,{scaleReady:true,readingsStale:false,riceSelectionAllowed:true});
  await poll();
  nextFetch=()=>{throw new TypeError('Failed to fetch');};
  await poll();
  assert.equal(elements.connection.hidden,false);
  assert.equal(elements['reading-state'].textContent,'Readings stale');
  assert.ok(rice.every(button=>button.disabled));
  await poll();
  assert.equal(elements.connection.hidden,true);
  assert.ok(rice.every(button=>!button.disabled));
  let release;
  const oldState=structuredClone(snapshot);
  nextFetch=()=>new Promise(resolve=>{release=()=>resolve(response(oldState));});
  const outstanding=poll();
  await settle();
  const before=requests.length;
  const action=rice[1].dispatch('click');
  await settle();
  assert.equal(requests.length,before);
  Object.assign(snapshot,{selectedRice:1,selectedRiceName:'Ganador',targetGrams:1818});
  release();
  await outstanding;
  await action;
  assert.equal(requests.at(-1).path,'/api/select');
  assert.equal(requests.at(-1).body,'rice=1');
  assert.equal(elements.target.textContent,'1.818 kg');
  assert.equal(elements['selected-name'].textContent,'Ganador');
  assert.ok(!/data-credit|type="range"|id="dev"|Start mock/i.test(page),'no simulated controls');
  assert.ok(requests.filter(request=>request.method==='POST').every(request=>request.path==='/api/select'));
  assert.ok(!/<(?:script|link|img)[^>]+(?:src|href)="https?:/i.test(page),'offline assets');
  console.log('UI tests passed: actual readings, adaptive units, 6.8% progress, stale/error status, locks, no resets or sensor writes, poll race.');
})().catch(error=>{console.error(error);process.exitCode=1;});
