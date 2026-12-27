// Les messages au lanceur (docs/port/MODS.md, "A mod's page").
let next = 1;
const waiting = new Map();
const pads = [];

window.addEventListener("message", (e) => {
  if (e.source !== window.parent || e.data?.openrac !== 1) return;
  if (e.data.event === "pad") {
    for (const f of pads) f(e.data.button, e.data.down);
    return;
  }
  const w = waiting.get(e.data.id);
  if (!w) return;
  waiting.delete(e.data.id);
  if (e.data.ok) w.resolve(e.data.value);
  else w.reject(new Error(e.data.error));
});

export function call(name, args = {}) {
  return new Promise((resolve, reject) => {
    const id = next++;
    waiting.set(id, { resolve, reject });
    window.parent.postMessage({ openrac: 1, id, call: name, args }, "*");
  });
}

export const onPad = (f) => pads.push(f);

// Peu de lectures a la fois : chacune passe par le lanceur.
let busy = 0;
const queue = [];
function pump() {
  while (busy < 12 && queue.length) {
    const job = queue.shift();
    busy++;
    job().finally(() => {
      busy--;
      pump();
    });
  }
}
function read(path, extra = {}) {
  return new Promise((resolve, reject) => {
    queue.push(() => call("read", { root: "levels", path, ...extra }).then(resolve, reject));
    pump();
  });
}

const text = new TextDecoder();

/** Les fichiers des niveaux, par "NN/chemin". */
export async function openLevels() {
  const files = new Map();
  for (const f of await call("list", { root: "levels" })) {
    const m = /(?:^|\/)level_(\d+)\/(.+)$/.exec(f.path);
    if (m) files.set(`${Number(m[1])}/${m[2]}`, f.path);
  }
  const need = (level, name) => {
    const path = files.get(`${level}/${name}`);
    if (!path) throw new Error(`${name} absent du niveau ${level}`);
    return path;
  };
  return {
    levels: [...new Set([...files.keys()].map((k) => Number(k.split("/")[0])))].sort((a, b) => a - b),
    has: (level, name) => files.has(`${level}/${name}`),
    names: (level, folder) =>
      [...files.keys()].filter((k) => k.startsWith(`${level}/${folder}/`)).map((k) => k.slice(k.indexOf("/") + 1)),
    bytes: async (level, name) => read(need(level, name)),
    json: async (level, name) => JSON.parse(text.decode(await read(need(level, name)))),
    /** L'en-tete d'un modele, sans ses maillages. */
    header: async (level, name) => {
      const path = need(level, name);
      const head = new DataView(await read(path, { start: 0, length: 20 }));
      return JSON.parse(text.decode(await read(path, { start: 20, length: head.getUint32(12, true) })));
    },
  };
}

export async function image(bytes) {
  return createImageBitmap(new Blob([bytes], { type: "image/png" }), {
    premultiplyAlpha: "none",
    colorSpaceConversion: "none",
  });
}

export function parseGlb(buffer) {
  const v = new DataView(buffer);
  const n = v.getUint32(12, true);
  const doc = JSON.parse(text.decode(new Uint8Array(buffer, 20, n)));
  return { doc, bin: 28 + n, buffer };
}

const SIZE = { SCALAR: 1, VEC2: 2, VEC3: 3, VEC4: 4 };
const TYPES = { 5120: Int8Array, 5121: Uint8Array, 5122: Int16Array, 5123: Uint16Array, 5125: Uint32Array, 5126: Float32Array };

/** Un accesseur en tableau serre. */
export function accessor(glb, index) {
  const a = glb.doc.accessors[index];
  const view = glb.doc.bufferViews[a.bufferView];
  const T = TYPES[a.componentType];
  const n = SIZE[a.type];
  const start = glb.bin + (view.byteOffset ?? 0) + (a.byteOffset ?? 0);
  const stride = view.byteStride ?? n * T.BYTES_PER_ELEMENT;
  if (stride === n * T.BYTES_PER_ELEMENT) return new T(glb.buffer.slice(start, start + a.count * stride));
  const out = new T(a.count * n);
  for (let i = 0; i < a.count; i++) out.set(new T(glb.buffer.slice(start + i * stride, start + i * stride + n * T.BYTES_PER_ELEMENT)), i * n);
  return out;
}

/** Le nom du fichier de texture d'un materiau, ou null. */
export function textureOf(doc, material) {
  const t = doc.materials?.[material]?.pbrMetallicRoughness?.baseColorTexture?.index;
  const uri = t === undefined ? undefined : doc.images?.[doc.textures[t].source]?.uri;
  return uri ? `textures/${uri.split("/").pop()}` : null;
}
