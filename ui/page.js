// Le visualiseur des couleurs du mod Haut contraste : une couleur par sorte d'objet et de decor,
// montree sur les modeles et les textures du jeu. Les choix sont gardes par le lanceur
// (mod-tools/haut-contraste/couleurs.json), ou le mod les relit en jeu.
import { accessor, call, image, onPad, openLevels, parseGlb, textureOf } from "./lanceur.js";
import { hex, meanLight, MODE, PACKS, Renderer } from "./rendu.js";

const KINDS = [
  { id: "ennemis", name: "Ennemis", auto: "#ff2020" },
  { id: "ratchet", name: "Ratchet", auto: "#3080ff", classes: [0] },
  { id: "boulons", name: "Boulons", auto: "#ffd000" },
  { id: "platine", name: "Boulon spécial", auto: "#ffffff" },
  { id: "caisses", name: "Caisses", auto: "#ffd000" },
  { id: "nanotech", name: "Nanotech", auto: "#20ff40" },
  { id: "munitions", name: "Munitions", auto: "#3080ff" },
  { id: "explosifs", name: "Caisses explosives", auto: "#ff6000" },
  { id: "allies", name: "Alliés", auto: "#20e0ff" },
  { id: "murs", name: "Murs", auto: null, decor: true },
  { id: "sols", name: "Sols", auto: null, decor: true },
  { id: "vegetation", name: "Plantes, petit décor", auto: null, decor: true },
  { id: "bords", name: "Bords", auto: "#ff26d9", decor: true },
];
const PALETTE = [
  ["Rouge", "#ff2020"], ["Orange", "#ff8000"], ["Jaune", "#ffd000"], ["Vert", "#20ff40"], ["Cyan", "#20e0ff"],
  ["Bleu", "#3080ff"], ["Violet", "#c040ff"], ["Rose", "#ff40d0"], ["Blanc", "#ffffff"], ["Gris", "#909090"], ["Noir", "#101010"],
];

const $ = (id) => document.getElementById(id);
const el = (tag, props = {}, ...children) => {
  const e = Object.assign(document.createElement(tag), props);
  e.append(...children);
  return e;
};

// ---- La langue : les textes de la page sont en francais, traduits par langues/<langue>.json ----

const LANGUES = ["fr", "en", "es", "de", "it"];
let words = {};
/** Un texte dans la langue choisie, {0} et {1} remplaces. */
const t = (text, ...values) => (words[text] ?? text).replace(/\{(\d)\}/g, (_, i) => values[i]);

async function useLanguage() {
  const saved = await call("storeGet", { key: "langue" }).catch(() => null);
  const system = navigator.language.slice(0, 2);
  const lang = LANGUES.includes(saved) ? saved : LANGUES.includes(system) ? system : "en";
  words = await fetch(`langues/${lang}.json`).then((r) => r.json());
  document.documentElement.lang = lang;
  const walk = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
  while (walk.nextNode()) {
    const node = walk.currentNode, text = node.data.trim();
    if (text && words[text]) node.data = node.data.replace(text, () => words[text]);
  }
  for (const e of document.querySelectorAll("[aria-label]")) e.setAttribute("aria-label", t(e.getAttribute("aria-label")));
  document.title = t(document.title);
  for (const k of KINDS) k.name = t(k.name);
  for (const p of PALETTE) p[0] = t(p[0]);
  $("langue").value = lang;
  $("langue").addEventListener("change", async () => {
    // La page repart dans la nouvelle langue ; le mod la prend au prochain demarrage du jeu.
    await call("storeSet", { key: "langue", value: $("langue").value }).catch(() => {});
    location.reload();
  });
}

const state = { tab: "objets", kind: "ennemis", level: 1, chosen: {}, run: 0 };
let store, data, gl, game; // game : rac1, rac2 ou rac3, celui dont la page est ouverte

const kindOf = (id) => KINDS.find((k) => k.id === id);
const colourOf = (id) => state.chosen[id] ?? kindOf(id).auto;
const say = (text) => ($("status").textContent = text);
const why = (e) => (e instanceof Error ? e.message : String(e));

// ---- Les couleurs ----

let saving = 0;
function choose(id, colour) {
  if (colour) state.chosen[id] = colour.toLowerCase();
  else delete state.chosen[id];
  applyColours();
  clearTimeout(saving);
  saving = setTimeout(() => {
    call("storeSet", { key: "couleurs", value: { ...state.chosen } }).then(
      () => ($("saved").textContent = t("Enregistré")),
      (e) => ($("saved").textContent = t("Pas enregistré : {0}", why(e))),
    );
  }, 250);
  $("saved").textContent = "";
}

function applyColours() {
  for (const k of KINDS) {
    const c = colourOf(k.id);
    gl.colours[k.id] = c ? hex(c) : null;
    k.input.value = c ?? "#808080";
    k.reset.disabled = !state.chosen[k.id];
    k.note.textContent = state.chosen[k.id] ?? (k.auto ? t("automatique") : t("automatique : gris"));
  }
  gl.redraw();
  if (state.tab === "textures") repaintGrid();
}

function buildKinds() {
  const box = $("kinds");
  for (const k of KINDS) {
    if (k.id === "ennemis") box.append(el("h2", { textContent: t("Personnages et objets") }));
    if (k.id === "murs") box.append(el("h2", { textContent: t("Décor (pack « murs et bords »)") }));
    k.input = el("input", { type: "color" });
    k.input.setAttribute("aria-label", t("Couleur : {0}", k.name));
    k.input.addEventListener("input", () => choose(k.id, k.input.value));
    k.note = el("small");
    const pick = el("button", { type: "button", className: "name" }, k.name, k.note);
    pick.addEventListener("click", () => select(k.id));
    k.reset = el("button", { type: "button", className: "auto", textContent: t("Auto"), title: t("Couleur automatique") });
    k.reset.setAttribute("aria-label", t("{0} : couleur automatique", k.name));
    k.reset.addEventListener("click", () => choose(k.id, null));
    k.pick = pick;
    k.row = el("div", { className: "kind" }, pick, k.reset, k.input);
    k.palette = el("div", { className: "palette", hidden: true });
    for (const [name, c] of PALETTE) {
      const b = el("button", { type: "button", title: name });
      b.style.background = c;
      b.setAttribute("aria-label", t("{0} : {1}", k.name, name));
      b.addEventListener("click", () => choose(k.id, c));
      k.palette.append(b);
    }
    box.append(k.row, k.palette);
  }
}

function select(id) {
  state.kind = id;
  const k = kindOf(id);
  if (state.tab === "niveau") {
    mark(); // le niveau montre deja tout
    return;
  }
  if (k.decor && state.tab === "objets") state.tab = "niveau";
  if (state.tab === "textures") $("group").value = { murs: "terrain", sols: "terrain", bords: "terrain", vegetation: "shrub" }[id] ?? "moby";
  show();
}

function mark() {
  for (const k of KINDS) {
    const on = k.id === state.kind;
    k.row.classList.toggle("on", on);
    k.palette.hidden = !on;
    k.pick.setAttribute("aria-pressed", on);
  }
  for (const t of ["objets", "niveau", "textures"]) $(`tab-${t}`).setAttribute("aria-selected", t === state.tab);
  $("model-box").hidden = state.tab !== "objets";
  $("group-box").hidden = state.tab !== "textures";
  $("grid").hidden = state.tab !== "textures";
  $("gl").hidden = $("help").hidden = state.tab === "textures";
}

// ---- Les niveaux ----

const manifests = new Map();
function manifest(level) {
  if (!manifests.has(level)) manifests.set(level, store.json(level, "manifest.json"));
  return manifests.get(level);
}

const classesOf = (k) => k.classes ?? data.classes[k.id] ?? [];
const className = (c) => data.noms[c] ? t(data.noms[c]) : t("Sans nom ({0})", c);

/** Ajoute les morceaux d'un modele ; `extra` rend ce qui change par morceau. */
async function addModel(level, path, run, extra) {
  const glb = parseGlb(await store.bytes(level, path));
  if (run !== state.run) return null;
  const min = [Infinity, Infinity, Infinity], max = [-Infinity, -Infinity, -Infinity];
  for (const mesh of glb.doc.meshes ?? []) {
    for (const p of mesh.primitives) {
      const at = p.attributes;
      if ((p.mode ?? 4) !== 4 || at.POSITION === undefined) continue;
      const position = accessor(glb, at.POSITION);
      for (let i = 0; i < position.length; i++) {
        min[i % 3] = Math.min(min[i % 3], position[i]);
        max[i % 3] = Math.max(max[i % 3], position[i]);
      }
      const name = textureOf(glb.doc, p.material);
      gl.add({
        position,
        normal: at.NORMAL === undefined ? null : accessor(glb, at.NORMAL),
        uv: at.TEXCOORD_0 === undefined ? null : accessor(glb, at.TEXCOORD_0),
        index: p.indices === undefined ? null : accessor(glb, p.indices),
        texture: gl.texture(name && store.has(level, name) ? name : null, async () => image(await store.bytes(level, name))),
        ...extra(glb, at),
      });
    }
  }
  return { min, max };
}

async function showObject(run) {
  const k = kindOf(state.kind);
  const { classes } = await manifest(state.level);
  if (run !== state.run) return;
  const here = classesOf(k).filter((c) => classes.moby[c] && store.has(state.level, classes.moby[c].mesh))
    .sort((a, b) => Number(!data.noms[a]) - Number(!data.noms[b]));
  const box = $("model");
  const old = Number(box.value);
  box.replaceChildren(...here.map((c) => el("option", { value: c, textContent: className(c) })));
  box.disabled = here.length < 2;
  if (!here.length) {
    say(t("{0} : rien dans ce niveau, choisissez-en un autre.", k.name));
    return;
  }
  const cls = here.includes(old) ? old : here[0];
  box.value = cls;
  const { mesh } = classes.moby[cls];
  const b = await addModel(state.level, mesh, run, () => ({ kind: k.id, mode: MODE.peint }));
  if (!b) return;
  const size = Math.hypot(...b.max.map((v, i) => v - b.min[i])) || 1;
  gl.look(b.max.map((v, i) => (v + b.min[i]) / 2), size * 1.15, size * 4);
  say(t("{0} : {1}", k.name, className(cls)));
}

/** Par classe : les matrices des copies et la lumiere moyenne de chaque case (0x80 = 1). */
function byClass(list) {
  const out = new Map();
  for (const i of list) {
    let c = out.get(i.class);
    if (!c) out.set(i.class, (c = { places: [], light: [], count: 0 }));
    c.places.push(...i.matrix);
    if (!i.colours?.length) continue;
    c.count++;
    i.colours.forEach((v, s) => {
      const sum = (c.light[s] ??= [0, 0, 0]);
      for (let k = 0; k < 3; k++) sum[k] += ((v >>> (8 * k)) & 255) / 128;
    });
  }
  return out;
}

function slotLight(glb, at, group) {
  if (at._LIGHT_SLOT === undefined || !group.count) return null;
  const slots = accessor(glb, at._LIGHT_SLOT);
  const out = new Float32Array(slots.length * 3);
  slots.forEach((s, i) => {
    const c = group.light[Math.min(s, group.light.length - 1)] ?? [group.count, group.count, group.count];
    for (let k = 0; k < 3; k++) out[i * 3 + k] = c[k] / group.count;
  });
  return out;
}

async function showLevel(run) {
  const level = state.level;
  say(t("Chargement du niveau…"));
  const [m, places] = await Promise.all([manifest(level), store.json(level, "placements.json")]);
  if (run !== state.run) return;
  // La vue part de Ratchet, la ou le niveau commence.
  const hero = places.mobys.find((x) => x.class === 0);
  const start = hero ? hero.matrix.slice(12, 15) : m.bounds[0].map((v, i) => (v + m.bounds[1][i]) / 2);
  start[2] += 1.5;
  gl.look(start, hero ? 9 : 80, 1500);
  // Derriere Ratchet, comme en jeu.
  if (hero) Object.assign(gl.camera, { yaw: hero.rotation[2] + Math.PI, pitch: 0.25 });

  const jobs = [];
  if (store.has(level, "terrain.glb")) {
    jobs.push(() => addModel(level, "terrain.glb", run, (glb, at) => {
      let light = null;
      if (at.COLOR_0 !== undefined) {
        const c = accessor(glb, at.COLOR_0);
        light = new Float32Array((c.length / 4) * 3);
        for (let i = 0; i < c.length / 4; i++) light.set(c.subarray(i * 4, i * 4 + 3), i * 3);
      }
      return { light, kind: null, mode: MODE.decor };
    }));
  }
  jobs.push(async () => {
    const answer = await fetch(`${game}/bords/${level}.bin`);
    if (!answer.ok) return;
    const position = new Float32Array(await answer.arrayBuffer());
    if (run === state.run && position.length) gl.add({ position, kind: "bords", mode: MODE.uni });
  });
  for (const [layer, prefix, mode, kind] of [["ties", "tie", MODE.decor, null], ["shrubs", "shrub", MODE.vegetation, "vegetation"]]) {
    for (const [cls, group] of byClass(places[layer] ?? [])) {
      const path = `${layer}/${prefix}_${cls}.glb`;
      if (!store.has(level, path)) continue;
      const matrices = new Float32Array(group.places);
      jobs.push(() => addModel(level, path, run, (glb, at) => ({ light: slotLight(glb, at, group), places: matrices, kind, mode })));
    }
  }
  for (const k of KINDS.filter((x) => !x.decor)) {
    for (const cls of classesOf(k)) {
      const model = m.classes.moby[cls];
      const list = places.mobys.filter((x) => x.class === cls);
      if (!model || !list.length || !store.has(level, model.mesh)) continue;
      const size = model.scale ?? 1; // les modeles des objets sont dans l'unite de leur classe
      const matrices = new Float32Array(list.flatMap((x) => x.matrix.map((v, i) => (i < 12 ? v * size : v))));
      jobs.push(() => addModel(level, model.mesh, run, () => ({ places: matrices, kind: k.id, mode: MODE.peint })));
    }
  }
  let done = 0, failed = 0;
  await Promise.all(jobs.map((job) => job().catch(() => failed++).then(() => {
    if (run === state.run) say(t("Chargement du niveau… {0} / {1}", ++done, jobs.length));
  })));
  if (run === state.run) say(failed ? t("{0} modèles n'ont pas pu être lus.", failed) : "");
}

// ---- Les textures ----

const GROUP = { terrain: "terrain", tie: "tie", shrub: "shrub", moby: "moby" };
let tiles = [];

/** Les textures des objets du niveau : a quelle sorte chacune sert. */
async function mobyTextures(level, run) {
  const { classes } = await manifest(level);
  const out = new Map();
  const jobs = [];
  for (const k of KINDS.filter((x) => !x.decor)) {
    for (const c of classesOf(k)) {
      const mesh = classes.moby[c]?.mesh;
      if (!mesh || !store.has(level, mesh)) continue;
      jobs.push(store.header(level, mesh).then((doc) => {
        doc.materials?.forEach((_, i) => {
          const t = textureOf(doc, i);
          if (t && !out.has(t)) out.set(t, { kind: k.id, of: className(c) });
        });
      }));
    }
  }
  await Promise.all(jobs);
  return run === state.run ? out : null;
}

async function showTextures(run) {
  const group = GROUP[$("group").value];
  const grid = $("grid");
  grid.replaceChildren();
  tiles = [];
  let used = null;
  if (group === "moby") {
    say(t("Lecture des modèles…"));
    used = await mobyTextures(state.level, run);
    if (!used) return;
  }
  const names = store.names(state.level, "textures").filter((n) => n.startsWith(`textures/${group}_`))
    .sort((a, b) => Number(used?.has(b) ?? 0) - Number(used?.has(a) ?? 0) || a.localeCompare(b));
  const seen = new IntersectionObserver((entries) => {
    for (const e of entries) {
      if (!e.isIntersecting) continue;
      seen.unobserve(e.target);
      const tile = tiles.find((t) => t.box === e.target);
      if (tile) void fill(tile, run);
    }
  }, { root: grid, rootMargin: "300px" });
  for (const name of names) {
    const use = used?.get(name);
    const before = el("canvas", { width: 1, height: 1 }), after = el("canvas", { width: 1, height: 1 });
    const short = name.slice(9, -4);
    before.setAttribute("aria-label", t("{0}, d'origine", short));
    after.setAttribute("aria-label", t("{0}, avec les couleurs", short));
    const kind = group === "moby" ? use?.kind : group === "shrub" ? "vegetation" : "murs";
    const label = group === "moby" ? (use ? t("{0} : {1}", kindOf(use.kind).name, use.of) : t("pas recolorée"))
      : group === "shrub" ? t("plantes, petit décor") : t("mur (haut) et sol (bas)");
    const box = el("figure", {}, el("div", { className: "pair" }, before, after), el("figcaption", { textContent: t("{0} : {1}", short, label) }));
    const tile = { name, box, before, after, kind, group };
    tiles.push(tile);
    grid.append(box);
    seen.observe(box);
  }
  say(names.length ? t("{0} textures : à gauche d'origine, à droite avec vos couleurs", names.length) : t("Pas de texture de ce type dans ce niveau."));
}

async function fill(tile, run) {
  try {
    const img = await image(await store.bytes(state.level, tile.name));
    if (run !== state.run) return;
    for (const c of [tile.before, tile.after]) Object.assign(c, { width: img.width, height: img.height });
    const g = tile.before.getContext("2d", { willReadFrequently: true });
    g.drawImage(img, 0, 0);
    tile.pixels = g.getImageData(0, 0, img.width, img.height);
    tile.mean = meanLight(img);
    paintTile(tile);
  } catch (e) {
    tile.box.append(el("p", { textContent: why(e) }));
  }
}

const repaintGrid = () => tiles.forEach((t) => t.pixels && paintTile(t));

/** Les memes comptes que rendu.js, a la lumiere moyenne du pack. */
function paintTile(t) {
  const pack = gl.pack;
  const { width, height, data: src } = t.pixels;
  const out = new ImageData(width, height);
  const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
  const factor = (kind) => {
    const c = colourOf(kind);
    const mean = pack.grey[0] + pack.grey[1] * t.mean;
    const wall = clamp(pack.wall / mean, ...pack.wallGain);
    const lift = kind === "murs" ? wall * (0.65 + 0.35 * pack.light) : pack.light;
    if (!c) return [lift, lift, lift];
    const gain = clamp(pack[kind] / (mean * (kind === "murs" ? wall : pack.light)), ...pack.tintGain);
    return hex(c).map((v) => v * lift * gain);
  };
  const decor = t.group !== "moby";
  const top = decor ? factor(t.kind) : null;
  const bottom = t.kind === "murs" ? factor("sols") : top;
  const paint = !decor && t.kind ? hex(colourOf(t.kind)) : null;
  for (let i = 0; i < src.length; i += 4) {
    const lum = (0.299 * src[i] + 0.587 * src[i + 1] + 0.114 * src[i + 2]) / 255;
    out.data[i + 3] = src[i + 3];
    if (!decor && !paint) {
      out.data.set(src.subarray(i, i + 3), i);
      continue;
    }
    const f = decor ? (i / 4 / width < height / 2 ? top : bottom) : paint;
    const v = decor ? pack.grey[0] + pack.grey[1] * lum : Math.min(1, clamp((lum - 0.35) * 1.25 + 0.35, 0, 1) * 1.6);
    for (let k = 0; k < 3; k++) out.data[i + k] = 255 * v * f[k];
  }
  t.after.getContext("2d").putImageData(out, 0, 0);
}

// ---- La page ----

function show() {
  const run = ++state.run;
  mark();
  gl.clear();
  tiles = [];
  say(t("Chargement…"));
  const view = { objets: showObject, niveau: showLevel, textures: showTextures }[state.tab];
  view(run).catch((e) => run === state.run && say(t("Impossible de lire : {0}", why(e))));
}

function setTab(tab) {
  state.tab = tab;
  if (tab === "objets" && kindOf(state.kind).decor) state.kind = "ennemis";
  show();
}

async function start() {
  gl = new Renderer($("gl"));
  await useLanguage();
  buildKinds();
  ({ game } = await call("info"));
  const [levels, saved, pack, info] = await Promise.all([
    openLevels(),
    call("storeGet", { key: "couleurs" }),
    call("storeGet", { key: "pack" }),
    fetch(`${game}/donnees.json`).then((r) => r.json()),
  ]);
  store = levels;
  data = info;
  // Les allies : seulement dans le jeu ou le mod en connait.
  for (const k of KINDS) if (k.id === "allies") k.row.hidden = !classesOf(k).length;
  for (const k of KINDS) if (/^#[0-9a-f]{6}$/i.test(saved?.[k.id] ?? "")) state.chosen[k.id] = saved[k.id];
  const known = store.levels.filter((l) => data.niveaux[l] && store.has(l, "manifest.json"));
  if (!known.length) throw new Error(t("aucun niveau : lancez d'abord le jeu une fois depuis le lanceur"));
  $("level").append(...known.map((l) => el("option", { value: l, textContent: t(data.niveaux[l]) })));
  state.level = known.includes(1) ? 1 : known[0];
  $("level").value = state.level;
  $("level").addEventListener("change", () => {
    state.level = Number($("level").value);
    show();
  });
  $("model").addEventListener("change", show);
  $("group").addEventListener("change", show);
  const usePack = (name) => {
    gl.pack = PACKS[name] ?? PACKS.sombre;
    gl.redraw();
    if (state.tab === "textures") repaintGrid();
  };
  $("pack").value = pack === "clair" ? "clair" : "sombre";
  usePack($("pack").value);
  $("pack").addEventListener("change", () => {
    usePack($("pack").value);
    call("storeSet", { key: "pack", value: $("pack").value }).catch(() => {});
  });
  $("original").addEventListener("change", () => {
    gl.original = $("original").checked;
    gl.redraw();
  });
  const tabs = ["objets", "niveau", "textures"];
  tabs.forEach((t, i) => {
    $(`tab-${t}`).addEventListener("click", () => setTab(t));
    $(`tab-${t}`).addEventListener("keydown", (e) => {
      const step = { ArrowRight: 1, ArrowLeft: -1 }[e.key];
      if (!step) return;
      const to = tabs[(i + step + 3) % 3];
      $(`tab-${to}`).focus();
      setTab(to);
    });
  });
  $("reset").addEventListener("click", () => KINDS.forEach((k) => choose(k.id, null)));
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") void call("close");
  });
  onPad((button, down) => {
    if (!down) return;
    if (button === "back") void call("close");
    else if (button === "left" || button === "right") gl.turn(button === "left" ? -0.2 : 0.2, 0);
    else if (button === "up" || button === "down") gl.zoom(button === "up" ? 0.85 : 1.18);
    else if (button === "prev" || button === "next") setTab(tabs[(tabs.indexOf(state.tab) + (button === "next" ? 1 : 2)) % 3]);
  });
  applyColours();
  show();
}

start().catch((e) => say(t("Impossible d'ouvrir le visualiseur : {0}", why(e))));
