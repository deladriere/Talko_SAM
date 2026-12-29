// SPDX-License-Identifier: MIT
'use strict';

const $ = id => document.getElementById(id);
const bankButtons = [...document.querySelectorAll('.banks button')];
const encoder = new TextEncoder();
const slotsPerBank = 10;

const examples = [
  'Hello human.', 'Welcome to the future.', 'I am a talking machine.', 'Are you ready?',
  'System online.', 'One two three four.', 'YES', 'NO', '/HEH4LOW WER4LD.', 'BUW4M, PEH4NX, CHAA4K.'
].map((text,i) => ({ kind: i < 8 ? 'T' : 'P', text }));
const readings = new Map([
  [examples[8].text, 'Hello world.'],
  [examples[9].text, 'Boom, Peng, Tschak.']
]);
const reading = item => item.kind === 'P' && readings.get(item.text.toUpperCase());
const empty = () => ({kind:'T',text:''});
const banks = bankButtons.map(() => ({
  slots: Array.from({length:10},empty), changed:new Set(), loaded:false
}));
let bank = 0, slot = 0, device = null, writable = false, busy = false;
const current = () => banks[bank];
const selected = () => current().slots[slot];
const bankName = () => 'U' + (bank + 1);
// Automatic suggestions are disposable. Preserve explicit edits across connections.
const suggested = new Set();
function canSuggest(i) {
  return !banks[0].changed.has(i) && !banks[0].slots[i].text;
}
function suggestEmptySlots() {
  const b = banks[0];
  examples.forEach((value,i) => {
    if (!canSuggest(i)) return;
    b.slots[i] = {...value};
    suggested.add(i);
  });
}
function isDraft(b) {
  return b.changed.size || (b === banks[0] && suggested.size);
}
const same = (a,b) => a.kind === b.kind && a.text === b.text;

class SerialLink {
  constructor(port, lost) {
    this.port = port;
    this.lost = lost;
    this.pending = null;
    this.closing = false;
  }

  async open() {
    await this.port.open({ baudRate: 115200 });
    this.reader = this.port.readable.getReader();
    this.writer = this.port.writable.getWriter();
    this.reading = this.read();
  }

  async read() {
    const decoder = new TextDecoder();
    let frame = null;
    try {
      while (true) {
        const { value, done } = await this.reader.read();
        if (done) break;
        for (const char of decoder.decode(value, { stream: true })) {
          if (char === '\x1e') {
            frame = '';
          } else if (char === '\x1f') {
            if (frame?.startsWith('SAMU ') && this.pending) {
              const { resolve, timer } = this.pending;
              this.pending = null;
              clearTimeout(timer);
              resolve(frame.slice(5));
            }
            frame = null;
          } else if (frame !== null) {
            frame = frame.length < 512 ? frame + char : null;
          }
        }
      }
    } catch (error) {
      this.reject(error);
    } finally {
      this.reject(new Error('The Talko disconnected.'));
      this.reader.releaseLock();
      if (!this.closing) this.lost();
    }
  }

  reject(error) {
    if (!this.pending) return;
    const { reject, timer } = this.pending;
    this.pending = null;
    clearTimeout(timer);
    reject(error);
  }

  async close() {
    if (this.closing) return;
    this.closing = true;
    if (this.reader) {
      await this.reader.cancel().catch(() => {});
      await this.reading;
    }
    if (this.writer) this.writer.releaseLock();
    await this.port.close().catch(() => {});
  }

  request(command) {
    if (this.pending) throw new Error('The Talko is already handling a request.');
    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        this.reject(new Error('Select Talko 2 S.A.M. 1.1 or later and close any other serial monitor.'));
        this.lost();
      }, 3500);
      this.pending = { resolve, reject, timer };
      this.writer.write(encoder.encode('SAMU ' + command + '\n')).catch(error => {
        this.reject(error);
        this.lost();
      });
    });
  }
}

function normalized(text) {
  return text.replace(/[\t\r\n]/g, ' ').trim();
}

function hex(text) {
  if (!text) return '-';
  if (!/^[\x20-\x7e]{1,96}$/.test(text))
    throw new Error('Use up to 96 ASCII characters.');
  return [...encoder.encode(text)].map(byte => byte.toString(16).padStart(2, '0')).join('');
}

function unhex(data) {
  if (data === '-') return '';
  if (!/^(?:[\da-f]{2}){1,96}$/i.test(data)) throw new Error('Invalid slot from the Talko.');
  return String.fromCharCode(...data.match(/../g).map(pair => parseInt(pair, 16)));
}

function message(text, error = false) {
  $('status').textContent = text;
  $('status').classList.toggle('error', error);
}

async function request(command, expected) {
  const reply = await device.request(command);
  if (reply.startsWith('ERR ')) throw new Error(errorMessage(reply.slice(4)));
  if (reply !== expected && !reply.startsWith(expected + ' '))
    throw new Error('Unexpected reply from the Talko.');
  return reply.slice(expected.length).trim();
}

function slotNumber(index) {
  return String(index + 1).padStart(2, '0');
}

const slotButtons = Array.from({ length: slotsPerBank }, (_, index) => {
  const entry = document.createElement('li');
  const button = document.createElement('button');
  button.type = 'button';
  for (const [value, className] of [[slotNumber(index), 'slot-number'], ['', 'slot-text'], ['', 'dirty']]) {
    const span = document.createElement('span');
    span.className = className;
    span.textContent = value;
    button.append(span);
  }
  button.addEventListener('click', () => {
    slot = index;
    showSlot();
  });
  entry.append(button);
  $('slots').append(entry);
  return button;
});

let displayedBank = -1;
let bankDisplayTimer;

function showBankDisplay(index) {
  if (index === displayedBank) return;
  const firstBank = displayedBank === -1;
  displayedBank = index;
  clearTimeout(bankDisplayTimer);
  $('bank-display').setAttribute('aria-label', 'Editor bank U' + (index + 1));
  const paths = ['M10 6H42', 'M45 10V39', 'M45 47V76', 'M42 80H10', 'M7 76V47', 'M7 39V10', 'M10 43H42'];
  const digit = [0x06, 0x5b, 0x4f, 0x66, 0x6d][index];
  const draw = mask => $('bank-segments').setAttribute('d', paths.filter((_, bit) => mask & (1 << bit)).join(' '));
  const showPrefix = () => {
    draw(0x3e);
    bankDisplayTimer = setTimeout(() => {
      draw(digit);
      bankDisplayTimer = setTimeout(showPrefix, 1200);
    }, 300);
  };
  if (firstBank) {
    draw(0x3e);
    bankDisplayTimer = setTimeout(() => {
      draw(digit);
      bankDisplayTimer = setTimeout(showPrefix, 900);
    }, 100);
  } else {
    draw(digit);
    bankDisplayTimer = setTimeout(showPrefix, 1000);
  }
}

const groups = {
  Vowels: 'IY:see IH:sit EH:bed AE:cat AA:father AH:cup AO:talk OH:hot UH:book UX:food AX:about IX:roses ER:bird EY:day AY:my OY:boy AW:now OW:go UW:you',
  Consonants: 'B:bat CH:chin D:dog DH:this F:fan G:go /H:hat J:jam K:key L:lip M:man N:no NX:sing P:pen R:red S:sun SH:she T:top TH:thin V:van W:we Y:yes Z:zoo ZH:vision',
  More: 'WH:when DX:city Q:catch /X:who LX:feel RX:car WX:glide YX:glide GX:go KX:cow UL:bottle UM:rhythm UN:button 1:stress 2:stress 3:stress 4:stress 5:stress 6:stress 7:stress 8:stress .:end ?:rise ,:pause -:break _:space'
};
const symbols = Object.values(groups).join(' ').split(' ').map(k => k.split(':')[0])
  .filter(code => !/^[1-8_]$/.test(code)).sort((a,b) => b.length-a.length);

function validate({kind,text}) {
  if (!text) return '';
  if (text.length > 96) return 'Use up to 96 characters.';
  if (kind === 'T') return /^[a-z0-9 .,?!'-]+$/i.test(text) && /[a-z0-9]/i.test(text)
    ? '' : "Use English letters, numbers, spaces and . , ? ! ' -";
  const line = text.toUpperCase();
  let count = 0;
  for (let i=0; i<line.length;) {
    if (++count > 64) return 'Use up to 64 phonemes, including spaces and punctuation.';
    if (' .,?-'.includes(line[i])) { i++; continue; }
    const token = symbols.find(code => line.startsWith(code,i));
    if (!token) return 'Check the phoneme at character ' + (i+1) + '.';
    i += token.length;
    if (/[1-8]/.test(line[i] || '')) i++;
  }
  return /[A-Z]/.test(line) ? '' : 'Enter a sound.';
}

function errorMessage(code) {
  return ({
    BUSY:'Stop playback before saving the bank.',
    STORAGE:'Could not read or write this bank. Export your draft before reconnecting.',
    TEXT:'Check the text and punctuation.',
    LENGTH:'The pronunciation is too long. Split it across two slots.',
    PHONEME:'Check the SAM phoneme codes and stress numbers.',
    INCOMPLETE:'The Talko needs all ten slots to save.'
  })[code] || 'Talko returned ' + code + '.';
}

function pack(item) {
  const clean = {kind:item.kind, text:normalized(item.text)};
  const issue = validate(clean);
  if (issue) throw new Error(issue);
  return clean.kind + hex(clean.text);
}

function paint() {
  const b = current(), item = selected(), isP = item.kind === 'P';
  const issue = validate({...item,text:normalized(item.text)});
  showBankDisplay(bank);
  bankButtons.forEach((button,i) => {
    button.setAttribute('aria-pressed',i === bank);
    button.textContent = 'U' + (i+1) + (banks[i].changed.size ? '·' : '');
  });
  slotButtons.forEach((button,i) => {
    const [,label,dirty] = button.children;
    const value = b.slots[i].text;
    const title = reading(b.slots[i]) || value;
    label.textContent = title || 'Empty';
    label.classList.toggle('empty', !value);
    button.title = title;
    button.classList.toggle('suggestion',bank === 0 && suggested.has(i));
    dirty.textContent = b.changed.has(i) ? '•' : '';
    button.setAttribute('aria-pressed',slot === i);
  });
  for (const button of document.querySelectorAll('button')) button.disabled = busy;
  const showing = suggested.size > 0;
  $('suggestion-note').hidden = bank !== 0 || (!showing && !examples.some((_,i) => canSuggest(i)));
  $('toggle-suggestions').textContent = showing ? 'Hide suggestions' : 'Show suggestions';
  $('suggestion-text').textContent = showing
    ? 'Amber phrases are suggestions. They stay in the editor until you save.'
    : 'Try suggestions in empty U1 slots. Your edits and saved phrases stay in place.';
  $('reading').textContent = reading(item) || '';
  $('reading').hidden = !reading(item);
  $('phrase').disabled = busy;
  $('english').setAttribute('aria-pressed',!isP);
  $('phones').setAttribute('aria-pressed',isP);
  $('phrase').placeholder = isP ? '/HEH4LOW WER4LD.' : 'Hello world.';
  $('hint').textContent = item.text.length + ' / 96  ·  ' + (issue || (isP ?
    'Add a stress digit from 1 to 8 after a sound.' : 'English words, digits and punctuation.'));
  $('hint').classList.toggle('error',Boolean(issue));
  $('connect').textContent = device ? 'Disconnect' : 'Connect Talko';
  $('read').disabled = busy || !writable;
  $('save').disabled = busy || !writable || !isDraft(b);
  $('preview').disabled = busy || !device || !item.text.trim() || Boolean(issue);
  $('stop').disabled = busy || !device;
  $('clear').disabled = busy || !item.text;
  $('convert').hidden = isP;
  $('convert').disabled = $('preview').disabled;
  $('keyboard-controls').disabled = busy;
  for (const key of $('keys').children) key.disabled = busy || (!isP && !!item.text);
  $('key-hint').textContent = !isP && item.text ?
    'Choose SAM phonemes to type codes, or connect and use Edit as phonemes to convert the text.' :
    'Select a sound to insert it at the cursor. Find pauses and stress under More.';
}

function showSlot() {
  $('slot-heading').textContent = bankName() + ' · Slot ' + slotNumber(slot);
  $('phrase').value = selected().text;
  $('codes').textContent = selected().kind === 'P' ? selected().text.toUpperCase() || '—' :
    'Preview on Talko to see the sounds.';
  paint();
  message(current().changed.size ? 'Unsaved changes in ' + bankName() + '.' :
    device ? writable ? bankName() + ' selected.' : 'Preview only. Storage unavailable.' :
    'Connect in desktop Chrome or Edge to preview and save.');
}

async function action(work) {
  if (busy) return;
  busy = true;
  paint();
  try { await work(); }
  catch (error) { message(error.message,true); }
  finally { busy = false; paint(); }
}

function edit(kind,text) {
  if (bank === 0) suggested.delete(slot);
  current().slots[slot] = {kind,text};
  current().changed.add(slot);
  showSlot();
}

function keyboard(group) {
  for (const tab of $('groups').children) tab.setAttribute('aria-pressed',tab.textContent === group);
  $('keys').replaceChildren();
  for (const entry of groups[group].split(' ')) {
    const [code,example] = entry.split(':');
    const key = document.createElement('button');
    key.textContent = code;
    const hint = document.createElement('small');
    hint.textContent = example;
    key.append(hint);
    key.onclick = () => {
      const field = $('phrase');
      field.setRangeText(code === '_' ? ' ' : code, field.selectionStart,field.selectionEnd,'end');
      edit('P',field.value);
      field.focus();
    };
    $('keys').append(key);
  }
  paint();
}
for (const group of Object.keys(groups)) {
  const tab = document.createElement('button');
  tab.textContent = group;
  tab.onclick = () => keyboard(group);
  $('groups').append(tab);
}

$('phrase').oninput = e => edit(selected().kind,e.target.value);
$('clear').onclick = () => edit('T','');
$('english').onclick = () => edit('T',selected().text);
$('phones').onclick = () => edit('P',selected().text);
$('preview').onclick = () => action(async () => {
  $('codes').textContent = await request('PREVIEW ' + pack(selected()),'OK CODES');
  message('Preview sent. No bank was written.');
});
$('convert').onclick = () => action(async () => {
  const codes = await request('CHECK ' + pack(selected()),'OK CODES');
  if (codes.length > 96) throw new Error('Shorten the English line to fit the phoneme editor.');
  edit('P',codes);
});
$('stop').onclick = () => action(async () => {
  await request('STOP','OK STOP');
  message('Playback stopped.');
});

async function readBank() {
  const values = [];
  for (let i=1;i<=10;i++) {
    const data = await request('READ ' + bankName() + ' ' + i,'OK SLOT');
    if (!/^[TP]/.test(data)) throw new Error('Invalid slot type.');
    values.push({kind:data[0],text:unhex(data.slice(1))});
  }
  return values;
}

async function loadBank(discard=false) {
  const data = await readBank(), b = current();
  if (discard) b.changed.clear();
  if (bank === 0) suggested.clear();
  b.slots = data.map((item,i) => b.changed.has(i) ? b.slots[i] : item);
  if (!discard && bank === 0 && !data.some(item => item.text) && !hideSuggestions)
    suggestEmptySlots();

  b.loaded = true;
  showSlot();
}

bankButtons.forEach((button,i) => button.onclick = () => action(async () => {
  bank = i;
  slot = 0;
  showSlot();
  if (writable && !current().loaded) await loadBank();
}));

function disconnect(link) {
  if (link !== device) return;
  device = null;
  writable = false;
  banks.forEach(b => { b.loaded = false; });
  $('connection').textContent = 'Disconnected';
  void link.close();
  paint();
  message('Disconnected. Unsaved edits are still in the editor.');
}

$('connect').onclick = () => action(async () => {
  if (device) return disconnect(device);
  if (!navigator.serial) throw new Error('USB needs desktop Chrome or Edge.');
  const port = await navigator.serial.requestPort();
  const link = new SerialLink(port,() => disconnect(link));
  device = link;
  try {
    await link.open();
    const [version,storage] = (await request('INFO','OK INFO')).split(' ');
    $('connection').textContent = 'S.A.M. ' + version;
    writable = storage === 'READY';
    if (writable) await loadBank();
    else showSlot();
  } catch (error) {
    disconnect(link);
    throw error;
  }
});

let hideSuggestions = false;
$('toggle-suggestions').onclick = () => {
  if (bank !== 0) return;
  hideSuggestions = suggested.size > 0;
  if (hideSuggestions) {
    for (const i of suggested) banks[0].slots[i] = empty();
    suggested.clear();
  } else {
    suggestEmptySlots();
  }
  showSlot();
};

$('read').onclick = () => action(async () => {
  if (current().changed.size && !confirm('Discard unsaved edits in ' + bankName() + '?')) return;
  await loadBank(true);
});
$('save').onclick = () => action(async () => {
  const b = current();
  const stored = await readBank();
  if (bank === 0 && suggested.size &&
      !confirm('Save U1 including the suggested phrases? To keep only your edits, cancel and choose Hide suggestions.')) return;
  const values = stored.map((item,i) => b.changed.has(i) || (bank === 0 && suggested.has(i)) ?
    {kind:b.slots[i].kind,text:normalized(b.slots[i].text)} : item);
  const replace = stored.flatMap((item,i) =>
    item.text && !same(item,values[i]) ? [slotNumber(i)] : []);
  if (replace.length && !confirm('Replace saved slots ' + replace.join(', ') + ' in ' + bankName() + '?')) return;
  await request('BEGIN ' + bankName(),'OK BEGIN');
  for (let i=0;i<10;i++) {
    try { await request('PUT ' + bankName() + ' ' + (i+1) + ' ' + pack(values[i]),'OK PUT'); }
    catch (error) {
      slot = i;
      showSlot();
      throw new Error('Slot ' + slotNumber(i) + '. ' + error.message);
    }
  }
  await request('SAVE ' + bankName(),'OK SAVE');
  const verified = await readBank();
  if (verified.some((item,i) => !same(item,values[i]))) throw new Error('Bank verification failed.');
  if (bank === 0) suggested.clear();
  b.slots = verified;
  b.changed.clear();
  b.loaded = true;
  showSlot();
  message('Saved and verified ' + bankName() + ' on Talko.');
});

function stage(values) {
  if (!Array.isArray(values) || !values.length || values.length > 10)
    throw new Error('Use one to ten lines.');
  values.forEach((item,i) => {
    if (!item || !['T','P'].includes(item.kind) || typeof item.text !== 'string')
      throw new Error('Invalid slot ' + slotNumber(i) + '.');
    const error = validate(item);
    if (error) throw new Error('Slot ' + slotNumber(i) + '. ' + error);
  });
  const b = current();
  if (values.some((_,i) => (b.slots[i].text && !(bank === 0 && suggested.has(i))) || b.changed.has(i)) &&
      !confirm('Replace slots 01–' + slotNumber(values.length-1) + ' in this editor draft?')) return;
  values.forEach(({kind,text},i) => {
    if (bank === 0) suggested.delete(i);
    b.slots[i] = {kind,text};
    b.changed.add(i);
  });
  slot = 0;
  showSlot();
  message('Draft loaded. Save bank writes these slots to Talko.');
}
$('examples').onclick = () => action(() => stage(examples));
$('paste').onclick = () => {
  $('bulk').returnValue = '';
  $('bulk').showModal();
};
$('bulk').onclose = () => {
  if ($('bulk').returnValue !== 'paste') return;
  action(() => stage($('lines').value.replace(/\n$/,'').split('\n').map(line =>
    /^\/p /i.test(line) ? {kind:'P',text:line.slice(3).trim()} : {kind:'T',text:line.trim()})));
};
$('export').onclick = () => {
  const file = {format:'Talko-SAM-1',bank:bankName(),slots:current().slots};
  const link = document.createElement('a');
  link.href = URL.createObjectURL(new Blob([JSON.stringify(file,null,2)],{type:'application/json'}));
  link.download = 'Talko-SAM-' + bankName() + '.json';
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href),1000);
};
$('import').onclick = () => $('file').click();
$('file').onchange = () => action(async () => {
  const file = $('file').files[0];
  $('file').value = '';
  if (!file) return;
  if (file.size > 32000) throw new Error('Select a SAM bank JSON file.');
  const data = JSON.parse(await file.text());
  if (data?.format !== 'Talko-SAM-1' || data.slots?.length !== 10)
    throw new Error('Select a SAM bank JSON file.');
  stage(data.slots);
});
window.addEventListener('beforeunload',event => {
  if (!banks.some(b => b.changed.size)) return;
  event.preventDefault();
  event.returnValue = '';
});
suggestEmptySlots();
keyboard('Vowels');
showSlot();
