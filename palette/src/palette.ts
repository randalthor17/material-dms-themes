// CLI: palette.js --color HEX [--type scheme-tonal-spot] [--contrast 0] [--mode light|dark] [--spec 2026] [--tokens FILE.json]
// Prints the JSON that `matugen json` imports ({colors:{role:{light,dark,default}}, ...}); extra keys come from --tokens.
import { readFileSync } from 'node:fs';
import { buildColors, DEFAULTS, fromDms, seedFromHex, Options } from './lib';

const a: Record<string, string> = {};
for (let i = 2; i < process.argv.length; i += 2) {
  const k = process.argv[i];
  if (!k.startsWith('--') || process.argv[i + 1] === undefined) { console.error(`bad argument: ${k}`); process.exit(2); }
  a[k.slice(2)] = process.argv[i + 1];
}
if (!a.color && !a.dms) { console.error('usage: palette --color HEX [--type T] [--contrast N] [--mode light|dark] [--spec 2021|2025|2026] [--tokens FILE]  |  palette --dms ~/.cache/dms/dms-colors.json [--tokens FILE]'); process.exit(2); }
const o: Options = { ...DEFAULTS, type: a.type ?? DEFAULTS.type, contrast: Number(a.contrast ?? DEFAULTS.contrast),
  spec: (a.spec ?? DEFAULTS.spec) as Options['spec'] };
let out: any;
if (a.dms) {
  const { colors, mode } = fromDms(JSON.parse(readFileSync(a.dms, 'utf8')), o);
  out = { colors, is_dark_mode: mode === 'dark', mode, scheme: 'dms', spec: 'dms' };
} else {
  const mode = (a.mode ?? 'dark') as 'light' | 'dark';
  const { colors, specVersion } = buildColors(seedFromHex(a.color), o, mode);
  out = { colors, is_dark_mode: mode === 'dark', mode, scheme: o.type, spec: specVersion };
}
if (a.tokens) Object.assign(out, JSON.parse(readFileSync(a.tokens, 'utf8')));
process.stdout.write(JSON.stringify(out, null, 2) + '\n');
