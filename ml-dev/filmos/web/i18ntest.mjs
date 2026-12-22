// Is the website's text all there, in English and in Thai?
//
// The pages carry both languages side by side: <span class="en">…</span><span class="th">…</span>, written in the
// HTML or made by app.js's T(en, th), and the header's TH/EN button (<html data-lang>) shows one of each pair. On
// every page, as a visitor sees it once the scripts have run:
//   - every .en has its .th right after it, and every .th its .en right before it;
//   - a pair's Thai is in Thai, unless it is the English on purpose (a name, a version, a menu item: a few words);
//   - a pair's links go to the same places in both languages;
//   - in English no Thai half shows, and after the button, in Thai, no English half shows.
// The Canon EOS install guide (install.html, #eos-guide) has its strings by key in assets/eos/i18n.js instead:
// every key in both languages, the Thai in Thai, the same links, and install.html's text as written (what a
// browser without JavaScript or a search engine reads) is the guide's English. And every question in faq.html has
// its answer, in both languages.
//
//   node ml-dev/filmos/web/i18ntest.mjs [site dir]      default: site
//
// Needs Playwright (pageserve.mjs). Not the film OS: the pages' text doesn't come from it.

import { readdir } from 'node:fs/promises';
import { resolve } from 'node:path';
import { serve, browser } from './pageserve.mjs';

const ROOT = resolve(process.argv[2] || 'site');
// every page, and the ones that draw more than one thing: each camera family, each PowerShot install step
const PAGES = [...(await readdir(ROOT)).filter((f) => f.endsWith('.html') && f !== '404.html').sort(),
  'try.html?cam=pshot', 'try.html?cam=sony', 'install.html?cam=sony',
  ...[1, 2, 3, 4, 5, 6, 7, 8].map((n) => `install.html?cam=pshot&step=${n}`)];
const SAME_WORDS = 3;          // a pair may be the same in both languages up to this many words
const SAME = new Set([]);      // guide keys that are rightly the same in both languages (none yet)

const server = await serve(ROOT);
const base = `http://127.0.0.1:${server.address().port}/`;
const b = await browser();
const problems = [];
const check = (what, wrong) => {
  console.log(`${wrong.length ? 'FAIL' : 'ok  '} ${what}${wrong.length ? ': ' + wrong.slice(0, 12).join(', ') + (wrong.length > 12 ? ` … (${wrong.length})` : '') : ''}`);
  problems.push(...wrong.map((w) => `${what}: ${w}`));
};
const THAI = /\p{Script=Thai}/u;
const words = (s) => s.split(/\s+/).filter((w) => /\p{L}/u.test(w)).length;

// every pair on the page as it is now, and the halves without a partner
const PAIRS = () => {
  const text = (el) => el.textContent.replace(/\s+/g, ' ').trim();
  const links = (el) => [...el.querySelectorAll('a')].map((a) => a.getAttribute('href')).sort().join(' ');
  const where = (el) => { const p = el.closest('[id]'); return (p ? '#' + p.id : el.parentElement.tagName.toLowerCase()) + ' "' + text(el).slice(0, 40) + '"'; };
  const pairs = [], lone = [];
  for (const en of document.querySelectorAll('.en')) {
    const th = en.nextElementSibling;
    if (!th || !th.classList.contains('th')) { lone.push('.en with no .th after it: ' + where(en)); continue; }
    pairs.push({ at: where(en), en: text(en), th: text(th), links: [links(en), links(th)] });
  }
  for (const th of document.querySelectorAll('.th')) {
    const en = th.previousElementSibling;
    if (!en || !en.classList.contains('en')) lone.push('.th with no .en before it: ' + where(th));
  }
  return { pairs, lone };
};
// halves of the other language that can be seen
const SHOWING = (cls) => [...document.querySelectorAll('.' + cls)].filter((el) => el.getClientRects().length && el.textContent.trim())
  .map((el) => '"' + el.textContent.replace(/\s+/g, ' ').trim().slice(0, 40) + '"');

try {
  const ctx = await b.newContext({ locale: 'en-US' });
  for (const name of PAGES) {
    const page = await ctx.newPage();
    page.on('pageerror', (e) => problems.push(`${name}: page error: ${e.message}`));
    await page.goto(base + name);
    await page.waitForLoadState('networkidle', { timeout: 20000 }).catch(() => {});
    const lang = await page.evaluate(() => document.documentElement.dataset.lang);
    if (lang !== 'en') problems.push(`${name}: an English browser gets "${lang}", not en`);
    const { pairs, lone } = await page.evaluate(PAIRS);
    check(`${name}: ${pairs.length} texts each in English and Thai`, lone);
    check(`${name}: the Thai is in Thai`, pairs.filter((p) => !THAI.test(p.th) && (p.th.toLowerCase() !== p.en.toLowerCase() || words(p.en) > SAME_WORDS))
      .map((p) => `${p.at}: "${p.th.slice(0, 50)}"`));
    check(`${name}: links the same in both languages`, pairs.filter((p) => p.links[0] !== p.links[1])
      .map((p) => `${p.at} (${p.links[0] || 'none'} / ${p.links[1] || 'none'})`));
    check(`${name}: in English, no Thai showing`, await page.evaluate(SHOWING, 'th'));
    await page.click('.lang');
    await page.waitForFunction(() => document.documentElement.dataset.lang === 'th', null, { timeout: 5000 }).catch(() => {});
    check(`${name}: in Thai, no English showing`, await page.evaluate(SHOWING, 'en'));
    // what was drawn after the switch is paired too
    check(`${name}: in Thai, every text still in both languages`, (await page.evaluate(PAIRS)).lone);
    await page.evaluate(() => localStorage.removeItem('mf-lang'));
    await page.close();
  }

  // the Canon EOS guide: its strings by key
  const page = await ctx.newPage();
  page.on('pageerror', (e) => problems.push(`install.html (guide): page error: ${e.message}`));
  await page.goto(base + 'install.html?cam=eos');
  await page.waitForSelector('#eos-guide:not([hidden])', { timeout: 10000 });
  await page.waitForFunction(async () => (await import('/assets/eos/i18n.js')).keys().en.length > 0, null, { timeout: 10000 });
  const g = await page.evaluate(async () => {
    const m = await import('/assets/eos/i18n.js');
    const doc = new DOMParser().parseFromString(await (await fetch('/install.html')).text(), 'text/html');
    const frag = (h) => { const t = document.createElement('template'); t.innerHTML = h; return t; };
    const norm = (h) => frag(h).innerHTML.replace(/\s+/g, ' ').trim();
    const links = (h) => [...frag(h).content.querySelectorAll('a')].map((a) => a.getAttribute('href')).sort().join(' ');
    const html = Object.fromEntries([...doc.querySelectorAll('#eos-guide [data-i18n]')].map((el) => [el.dataset.i18n, el.innerHTML]));
    const { en, th } = m.keys();
    const root = document.documentElement, was = root.dataset.lang;
    const inLang = (l) => { root.dataset.lang = l; return Object.fromEntries([...new Set([...en, ...th])].map((k) => [k, m.T(k)])); };
    const E = inLang('en'), H = inLang('th');
    root.dataset.lang = was;
    const kind = (v) => typeof v;
    return {
      onlyEn: en.filter((k) => !th.includes(k)), onlyTh: th.filter((k) => !en.includes(k)),
      notThai: th.filter((k) => typeof H[k] === 'string' && (H[k] === E[k] || !/\p{Script=Thai}/u.test(H[k]))),
      kinds: en.filter((k) => th.includes(k) && kind(E[k]) !== kind(H[k])),
      links: en.filter((k) => typeof E[k] === 'string' && typeof H[k] === 'string' && links(E[k]) !== links(H[k]))
        .map((k) => `${k} (${links(E[k]) || 'none'} / ${links(H[k]) || 'none'})`),
      written: Object.keys(html).filter((k) => typeof E[k] !== 'string' || norm(html[k]) !== norm(E[k])),
      unknown: Object.keys(html).filter((k) => !en.includes(k)),
      count: en.length, inPage: Object.keys(html).length,
    };
  });
  check(`the EOS guide: ${g.count} strings, each in English and Thai`, [...g.onlyEn.map((k) => `${k} has no Thai`), ...g.onlyTh.map((k) => `${k} has no English`)]);
  check('the EOS guide: the Thai is in Thai', g.notThai.filter((k) => !SAME.has(k)));
  check('the EOS guide: a string or a function in both languages', g.kinds);
  check('the EOS guide: links the same in both languages', g.links);
  check(`the EOS guide: install.html's ${g.inPage} texts as written are the guide's English`, [...g.unknown.map((k) => `${k} is not a key`), ...g.written.filter((k) => !g.unknown.includes(k))]);
  await page.close();

  // the FAQ: every question has its answer, both in both languages
  const faq = await ctx.newPage();
  await faq.goto(base + 'faq.html');
  const qs = await faq.evaluate(() => [...document.querySelectorAll('main details')].map((d, i) => {
    const s = d.querySelector('summary'), a = [...d.children].filter((el) => el !== s);
    const both = (el) => !!el && !!el.querySelector('.en') && !!el.querySelector('.th');
    return { i: i + 1, q: (s?.textContent || '').trim().slice(0, 40), ok: both(s) && a.some(both) };
  }));
  check(`faq.html: ${qs.length} questions, each with its answer, in both languages`,
    [...(qs.length ? [] : ['no questions']), ...qs.filter((q) => !q.ok).map((q) => `question ${q.i} "${q.q}"`)]);
  await faq.close();
} catch (e) {
  problems.push(e.message);
} finally {
  await b.close();
  server.close();
}
if (problems.length) {
  console.log(`i18ntest: FAILED\n${problems.slice(0, 60).map((p) => `  ${p}`).join('\n')}`);
  process.exit(1);
}
console.log('i18ntest: all passed');
