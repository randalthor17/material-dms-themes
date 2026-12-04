// Pure palette logic (no I/O): scheme selection and colour-role computation with material-color-utilities.
// Always asks for the newest spec ('2026'); the library falls back per variant (tonal-spot/vibrant/expressive/neutral -> 2025,
// content/fidelity/rainbow/fruit-salad/monochrome -> 2021, cmf -> 2026), so we never pin an older spec ourselves.
import {
  argbFromHex, Blend, blueFromArgb, DynamicColor, greenFromArgb, Hct, hexFromArgb, MaterialDynamicColors, redFromArgb,
  SchemeCmf, SchemeContent, SchemeExpressive, SchemeFidelity, SchemeFruitSalad, SchemeMonochrome, SchemeNeutral,
  SchemeRainbow, SchemeTonalSpot, SchemeVibrant,
} from '../../mcu/index';

export const SCHEMES: Record<string, any> = {
  'scheme-cmf': SchemeCmf, 'scheme-content': SchemeContent, 'scheme-expressive': SchemeExpressive,
  'scheme-fidelity': SchemeFidelity, 'scheme-fruit-salad': SchemeFruitSalad, 'scheme-monochrome': SchemeMonochrome,
  'scheme-neutral': SchemeNeutral, 'scheme-rainbow': SchemeRainbow, 'scheme-tonal-spot': SchemeTonalSpot,
  'scheme-vibrant': SchemeVibrant,
};

export interface Options { type: string; contrast: number; spec: '2021' | '2025' | '2026'; platform: 'phone' | 'watch'; }
export const DEFAULTS: Options = { type: 'scheme-tonal-spot', contrast: 0, spec: '2026', platform: 'phone' };

export const snake = (n: string) => n.replace(/[A-Z]/g, c => `_${c.toLowerCase()}`).replace(/(\D)(\d)/g, '$1_$2');

export function colorEntry(argb: number) {
  const hex = hexFromArgb(argb);
  const r = redFromArgb(argb), g = greenFromArgb(argb), b = blueFromArgb(argb);
  return {
    hex, hex_stripped: hex.slice(1), hex_alpha: `${hex}ff`, hex_alpha_stripped: `${hex.slice(1)}ff`,
    csv: `${r},${g},${b}`, rgb: `rgb(${r}, ${g}, ${b})`, rgba: `rgba(${r}, ${g}, ${b}, 1)`,
    red: String(r), green: String(g), blue: String(b), alpha: '1',
  };
}

export function makeSchemes(seed: number, o: Options) {
  const S = SCHEMES[o.type];
  if (!S) throw new Error(`unknown scheme type ${o.type}; one of ${Object.keys(SCHEMES).join(', ')}`);
  const hct = Hct.fromInt(seed);
  return { light: new S(hct, false, o.contrast, o.spec, o.platform), dark: new S(hct, true, o.contrast, o.spec, o.platform) };
}

/** Every role MaterialDynamicColors exposes, as {light, dark, default} entries (default = `mode`). */
export function buildColors(seed: number, o: Options, mode: 'light' | 'dark') {
  const s = makeSchemes(seed, o);
  const mdc: any = new MaterialDynamicColors();
  const colors: Record<string, any> = {};
  const put = (name: string, l: number, d: number) => {
    const le = colorEntry(l), de = colorEntry(d);
    colors[name] = { light: le, dark: de, default: mode === 'dark' ? de : le };
  };
  for (const key of Object.getOwnPropertyNames(Object.getPrototypeOf(mdc))) {
    if (key === 'constructor' || typeof mdc[key] !== 'function' || mdc[key].length) continue;
    const dc = mdc[key]();
    if (dc instanceof DynamicColor) put(snake(dc.name), dc.getArgb(s.light), dc.getArgb(s.dark));
  }
  put('source_color', seed, seed);
  Object.assign(colors, buildCustom(seed, o, mode));
  return { colors, specVersion: s.light.specVersion as string };
}

// Status colours Material has no roles for. Harmonized toward the seed (Blend.harmonize), then a scheme of the same
// type is built from them and its primary roles become <name>, on_<name>, <name>_container, on_<name>_container.
export const CUSTOM_COLORS: Record<string, string> = { success: '#2E9E4F', warning: '#E8A000' };

export function buildCustom(seed: number, o: Options, mode: 'light' | 'dark') {
  const out: Record<string, any> = {};
  const mdc: any = new MaterialDynamicColors();
  for (const [name, hex] of Object.entries(CUSTOM_COLORS)) {
    const s = makeSchemes(Blend.harmonize(argbFromHex(hex), seed), o);
    const put = (n: string, role: string) => {
      const l = colorEntry(mdc[role]().getArgb(s.light)), d = colorEntry(mdc[role]().getArgb(s.dark));
      out[n] = { light: l, dark: d, default: mode === 'dark' ? d : l };
    };
    put(name, 'primary'); put(`on_${name}`, 'onPrimary');
    put(`${name}_container`, 'primaryContainer'); put(`on_${name}_container`, 'onPrimaryContainer');
  }
  return out;
}

export const seedFromHex = (hex: string) => argbFromHex(hex);

/** Palette from DankMaterialShell's ~/.cache/dms/dms-colors.json ({mode, colors:{dark:{role:'#hex'}, light:{...}}}).
 *  DMS owns scheme type, contrast, spec and mode; we only add the status colours Material has no roles for. */
export function fromDms(dms: any, o: Options) {
  const colors: Record<string, any> = {};
  const mode: 'light' | 'dark' = dms.mode === 'light' ? 'light' : 'dark';
  for (const role of Object.keys(dms.colors.dark)) {
    if (!(role in dms.colors.light)) continue;
    const l = colorEntry(argbFromHex(dms.colors.light[role])), d = colorEntry(argbFromHex(dms.colors.dark[role]));
    colors[role] = { light: l, dark: d, default: mode === 'dark' ? d : l };
  }
  const seed = argbFromHex(dms.colors.dark.source_color ?? dms.colors.dark.primary);
  Object.assign(colors, buildCustom(seed, { ...o, type: 'scheme-tonal-spot' }, mode));
  return { colors, mode };
}
