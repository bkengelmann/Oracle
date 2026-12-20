// Runs the model off the main thread so the eye keeps swirling while it writes.
importScripts('oracle-core.js');

// Same settings as firmware/src/config.h
const CFG = { temperature: 0.85, topP: 0.9, maxTokens: 60, minChars: 24, maxChars: 150, maxTries: 10, minFluency: -0.72 };

const FORCED_OPENINGS = [
  'The {CARD} has been waiting',
  'The {CARD} will find you',
  'Before the moon is full, the {CARD} will',
  'The cards have spoken: the {CARD} will',
  'The {CARD} is',
  'Watch for the {CARD}. It',
];
const FORCED_FALLBACKS = [
  'The {CARD} was chosen for you long before you touched the deck.',
  'The {CARD} has been waiting in the dark for your hand. It found it.',
  'Before the candle gutters, the {CARD} will be in your hand.',
];
const EMERGENCY_LINES = [
  'The spirits are quiet tonight. They are listening to you instead.',
  'Something old has been waiting for you to be ready. You are almost ready.',
  'The door you closed last winter has not forgotten the sound of your hand.',
  'Your shadow arrived a moment before you did.',
];

let model = null, filter = null;

function rand() {
  const a = new Uint32Array(1);
  crypto.getRandomValues(a);
  return a[0] / 4294967296;
}
const pick = (arr) => arr[Math.floor(rand() * arr.length)];

function write(prefix) {
  for (let t = 0; t < CFG.maxTries; t++) {
    const r = model.generate({ temperature: CFG.temperature, topP: CFG.topP, maxTokens: CFG.maxTokens, prefix, rand });
    if (r.score >= CFG.minFluency && filter.ok(r.text, CFG.minChars, CFG.maxChars)) {
      filter.remember(r.text);
      return { text: r.text, tries: t + 1 };
    }
  }
  return null;
}

async function load(base) {
  const get = async (p) => { const r = await fetch(base + p); if (!r.ok) throw new Error(p + ' ' + r.status); return r.arrayBuffer(); };
  const [mb, tb, kb] = await Promise.all([get('firmware/data/model.bin'), get('firmware/data/tokenizer.bin'), get('web/known.bin')]);
  model = new OracleCore.Model(mb, tb);
  filter = new OracleCore.Filter(new Uint32Array(kb));
}

onmessage = async (e) => {
  const m = e.data;
  try {
    if (m.type === 'load') {
      await load(m.base);
      postMessage({ type: 'ready' });
    } else if (m.type === 'prophesy') {
      const t0 = performance.now();
      let text, tries = 0, kind = 'free';
      if (!model) {
        text = pick(EMERGENCY_LINES); kind = 'emergency';
      } else if (m.card) {
        kind = 'card';
        const r = write(pick(FORCED_OPENINGS).replace('{CARD}', m.card));
        if (r) { text = r.text; tries = r.tries; } else { text = pick(FORCED_FALLBACKS).replace('{CARD}', m.card); kind = 'card-fallback'; }
      } else {
        const r = write('');
        if (r) { text = r.text; tries = r.tries; } else { text = pick(EMERGENCY_LINES); kind = 'emergency'; }
      }
      postMessage({ type: 'line', id: m.id, text, tries, kind, ms: Math.round(performance.now() - t0) });
    }
  } catch (err) {
    postMessage({ type: 'error', id: m.id, message: String(err && err.message || err) });
  }
};
