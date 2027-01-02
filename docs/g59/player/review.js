'use strict';
const $ = id => document.getElementById(id);
const sets = {A:[1,2], B:[3,4,5,6], C:[7,8], D:[9,10], E:[11,12], F:[13,14], G:[15,16]};
const fields = ['use','change','area','why','local','seen','writing'];
const version = 'street-59-1';
let session, ready = false, dirty = false;

function shuffle(items) {
  const a = [...items];
  for (let i = a.length-1; i > 0; i--) {
    const j = Math.floor(Math.random()*(i+1));
    [a[i],a[j]] = [a[j],a[i]];
  }
  return a;
}

function start() {
  if (!$('familiar').value || !$('prior').value) {
    $('error').textContent = 'Please choose both answers or select unsure.';
    return;
  }
  // The second exposure is always at least nine clips later.
  const first = shuffle(pairs).map(pair => shuffle(pair));
  const second = [...shuffle(first.slice(0,8)), ...shuffle(first.slice(8))];
  session = {
    version, code:crypto.getRandomValues(new Uint32Array(1))[0].toString(16).padStart(8,'0'),
    familiar:$('familiar').value, prior:$('prior').value,
    profile:shuffle(['high','m4'])[0], weather:shuffle(['day','rain'])[0],
    order:[...first.map(p=>p[0]),...second.map(p=>p[1]),...shuffle(Object.keys(sets))],
    answers:{}, index:0, stage:1, clothing:'', language:''
  };
  dirty = true;
  show();
}

function record() {
  const id = session.order[session.index];
  if (id) {
    const row = session.answers[id] ||= {};
    for (const key of fields) row[key] = key === 'writing' ? $(key).checked : $(key).value.trim();
  }
  session.clothing = $('clothing').value.trim();
  session.language = $('language').value.trim();
}

function media(id) {
  const panel = $('media');
  panel.replaceChildren();
  ready = false;
  $('next').disabled = $('unsure').disabled = true;
  function enable() {
    ready = true;
    $('next').disabled = $('unsure').disabled = false;
  }
  function failed() {
    $('error').textContent = 'Media unavailable. Save your progress and reopen with all folders present in a browser that plays MP4.';
  }
  if (sets[id]) {
    let remaining = sets[id].length;
    for (const n of sets[id]) {
      const img = new Image();
      img.alt = 'View ' + (panel.childElementCount+1);
      img.onload = () => { if (!--remaining) enable(); };
      img.onerror = failed;
      img.src = '../../g46/' + session.profile + '-' + session.weather + '/' + String(n).padStart(2,'0') + '.jpg';
      panel.append(img);
    }
  } else {
    const video = document.createElement('video');
    video.playsInline = video.controls = video.muted = true;
    video.onended = enable;
    video.onerror = failed;
    video.src = 'clips/' + id + '.mp4';
    panel.append(video);
    video.play().catch(()=>{}); // Controls remain available if autoplay is off.
  }
}

function show() {
  const i = session.index, id = session.order[i];
  $('error').textContent = $('status').textContent = '';
  $('intro').hidden = true;
  $('code').textContent = 'Your code · ' + session.code;
  $('task').hidden = !id;
  $('save').hidden = !id;
  $('finish').hidden = !!id;
  if (!id) {
    $('media').replaceChildren();
    $('clothing').value = session.clothing;
    $('language').value = session.language;
    window.scrollTo(0,0);
    return;
  }
  const row = session.answers[id] || {};
  for (const key of fields) {
    if (key === 'writing') $(key).checked = !!row[key];
    else $(key).value = row[key] || '';
  }
  document.querySelector('progress').value = i;
  $('count').textContent = sets[id] ? 'Street views · ' + (i-31) + ' of 7' : 'Clip ' + (i+1) + ' of 32 · Watch to the end';
  $('changeLabel').hidden = !sets[id];
  $('useLabel').textContent = sets[id] ?
    'What is each stretch used for? Describe the ground floors and what people are doing.' :
    'What is this street used for? What are people doing here?';
  media(id);
  stage();
  $('count').focus();
}

function stage() {
  const first = session.stage === 1;
  $('first').hidden = !first;
  $('second').hidden = first;
  $('next').textContent = first ? 'Continue' : session.index === 38 ? 'Finish sets' : 'Next street';
  for (const key of fields.slice(0,-1)) {
    $(key).required = first ? key==='use' || (key==='change' && !$('changeLabel').hidden) :
      ['area','why','local','seen'].includes(key);
  }
}

$('answer').onsubmit = event => {
  event.preventDefault();
  if (!ready) return;
  record();
  for (const key of fields) {
    if ($(key).required && !$(key).value.trim()) {
      $(key).focus();
      return;
    }
  }
  dirty = true;
  $('status').textContent = '';
  if (session.stage === 1) {
    session.stage = 2;
    stage();
    $('area').focus();
  } else {
    session.index++;
    session.stage = 1;
    show();
  }
};
$('unsure').onclick = () => {
  for (const key of fields) {
    if ($(key).required && !$(key).value.trim()) $(key).value = 'Unsure';
  }
  dirty = true;
};
$('start').onclick = start;
$('download').onclick = $('save').onclick = () => {
  record();
  const a = document.createElement('a');
  a.href = URL.createObjectURL(new Blob([JSON.stringify(session,null,2)],{type:'application/json'}));
  a.download = 'streets-' + session.code + (session.index === 39 ? '' : '-partial') + '.json';
  a.click();
  setTimeout(()=>URL.revokeObjectURL(a.href),3000);
  dirty = false;
  $('status').textContent = 'Check Downloads for ' + a.download + '.';
};
$('resume').onchange = async event => {
  try {
    const data = JSON.parse(await event.target.files[0].text());
    const same = (a,b) => [...a].sort().join() === [...b].sort().join();
    if (data.version !== version || !/^[a-f0-9]{8}$/.test(data.code) ||
        !['high','m4'].includes(data.profile) || !['day','rain'].includes(data.weather) ||
        !Array.isArray(data.order) || !same(data.order.slice(0,32),pairs.flat()) ||
        !same(data.order.slice(32),Object.keys(sets)) || !Number.isInteger(data.index) ||
        data.index < 0 || data.index > 39 || ![1,2].includes(data.stage) ||
        !data.answers || !data.order.slice(0,data.index).every(id=>data.answers[id]?.area)) throw Error();
    session = data;
    show();
  } catch {
    $('error').textContent = 'Choose a saved JSON file from this street review.';
  }
};
document.addEventListener('input',()=>{ if(session) dirty = true; });
window.onbeforeunload = event => { if(dirty) {event.preventDefault(); event.returnValue = true;} };
