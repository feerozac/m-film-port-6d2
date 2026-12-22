// The page reads the release zips' names as ml-dev/tools/zipname.py does: site/assets/js/releases.js's parseZip
// and cameraZip, given the cases ml-dev/tools/zipnametest.py sends on stdin:
//   { cases: { <name>: <what zipname.parse gives, or null> }, assets: [{ name, browser_download_url }],
//     platforms: [<every camera built>] }
//
//   python3 ml-dev/tools/zipnametest.py      (which runs this)

import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

const src = readFileSync(fileURLToPath(new URL('../../../site/assets/js/releases.js', import.meta.url)), 'utf8');
// as a module whatever node thinks of a .js with no package.json beside it
const { parseZip, cameraZip } = await import('data:text/javascript,' + encodeURIComponent(src));

const input = JSON.parse(readFileSync(0, 'utf8'));
let fails = 0;
function check(what, got, want) {
  const ok = JSON.stringify(got) === JSON.stringify(want);
  fails += !ok;
  console.log(`${ok ? 'ok  ' : 'FAIL'} js: ${what}` + (ok ? '' : `: got ${JSON.stringify(got)}, want ${JSON.stringify(want)}`));
}

const keys = ['kind', 'platform', 'version', 'variant', 'beta'];
const norm = (z) => (z ? Object.fromEntries(keys.map((k) => [k, z[k]])) : null);
for (const [name, want] of Object.entries(input.cases)) check(`reads ${name}`, norm(parseZip(name)), want);

// a release as 0.2.5's will be: the tables, the -nodark builds, every camera's zip
const release = { tag: 'v0.2.5', assets: input.assets };
const missed = input.platforms.filter((p) => {
  const a = cameraZip(release, p);
  const z = a && parseZip(a.name);
  return !(z && z.kind === 'camera' && z.platform === p && !z.variant && z.version === '0.2.5');
});
check(`cameraZip finds each of the ${input.platforms.length} cameras' 0.2.5 zip`, missed, []);
check('cameraZip: not the -nodark build', cameraZip({ assets: [{ name: 'mfilm-6d-116-0.2.5-nodark.zip' }] }, '6D.116'), null);
check('cameraZip: a 0.2.4 release', cameraZip({ assets: [{ name: 'M-Film-0.2.4-tables.zip' },
  { name: 'M-Film-0.2.4-camera-6D.116-nodark.zip' }, { name: 'M-Film-0.2.4-camera-6D.116.zip' }] }, '6D.116'),
  { name: 'M-Film-0.2.4-camera-6D.116.zip' });
check('cameraZip: a release before 0.2.4', cameraZip({ assets: [{ name: 'M-Film-tables.zip' },
  { name: 'M-Film-camera-EOSM.202.zip' }] }, 'EOSM.202'), { name: 'M-Film-camera-EOSM.202.zip' });
check('cameraZip: a _BETA camera', cameraZip({ assets: [{ name: 'mfilm-eosm2-103-0.2.5_BETA.zip' }] }, 'EOSM2.103'),
  { name: 'mfilm-eosm2-103-0.2.5_BETA.zip' });
check('cameraZip: EOSM is not EOSM2', cameraZip({ assets: [{ name: 'mfilm-eosm2-103-0.2.5_BETA.zip' }] }, 'EOSM.103'), null);
check('cameraZip: no release', cameraZip(null, 'EOSM.202'), null);

process.exit(fails ? 1 : 0);
