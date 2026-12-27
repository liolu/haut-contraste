// Le dessin WebGL 2. Les couleurs suivent celles du jeu : la peinture du port (mesh.frag,
// paint_texel et paint_shine) pour les objets, contraste/make_pack.py et murs.py pour le decor.
const VERT = `#version 300 es
layout(location=0) in vec3 position; layout(location=1) in vec3 normal; layout(location=2) in vec2 uv;
layout(location=3) in vec3 light; layout(location=4) in mat4 place;
uniform mat4 view, proj; out vec3 wpos, wnormal, vlight; out vec2 vuv;
void main() { vec4 w = place * vec4(position, 1.0); wpos = w.xyz; wnormal = mat3(place) * normal; vuv = uv; vlight = light;
  gl_Position = proj * view * w; }`;
const FRAG = `#version 300 es
precision highp float;
in vec3 wpos, wnormal, vlight; in vec2 vuv; out vec4 o;
uniform sampler2D tex; uniform int mode; uniform vec3 eye, colour, wall, ground; uniform float mean, lightMean; uniform vec2 greyRange, lift, wallGain, tintGain;
uniform vec4 target; // clarte visee : mur neutre, puis mur, sol et plantes teintes
 uniform bool tinted, wallTinted, groundTinted;
const vec3 LUM = vec3(0.299, 0.587, 0.114);
// Un gris du pack, eclairci comme murs.py puis teinte.
vec3 decor(float grey, float light, vec3 tint, bool on, float aim, bool isWall) {
  float g = grey, lit;
  if (isWall) { float gain = clamp(target.x / mean, wallGain.x, wallGain.y); g *= gain * (0.65 + 0.35 * light); lit = mean * gain; }
  else { g *= light; lit = mean * lightMean; }
  return on ? g * tint * clamp(aim / lit, tintGain.x, tintGain.y) : vec3(g);
}
void main() {
  vec4 t = texture(tex, vuv);
  if (mode == 3) { o = vec4(colour, 1.0); return; }
  if (t.a < 0.3) discard;
  vec3 flatN = normalize(cross(dFdx(wpos), dFdy(wpos)));
  vec3 to = normalize(eye - wpos);
  vec3 n = dot(wnormal, wnormal) > 1e-9 ? normalize(wnormal) : flatN;
  if (dot(n, to) < 0.0) n = -n;
  float shade = 0.6 + 0.4 * max(dot(n, normalize(vec3(0.4, 0.3, 0.85))), 0.0);
  if (mode == 0) { o = vec4(t.rgb * vlight, 1.0); return; }
  if (mode == 1) {
    float grey = clamp((dot(t.rgb, LUM) - 0.35) * 1.25 + 0.35, 0.0, 1.0) * 1.6;
    vec3 c = min(grey, 1.0) * colour * shade;
    float high = pow(max(dot(n, normalize(normalize(vec3(0.4, 0.3, 0.85)) + to)), 0.0), 24.0);
    float rim = pow(1.0 - max(dot(n, to), 0.0), 2.5);
    o = vec4(min(c + colour * 0.9 * rim + 0.35 * high, vec3(1.0)), 1.0); return;
  }
  float grey = greyRange.x + greyRange.y * dot(t.rgb, LUM), light = clamp(lift.x + lift.y * dot(vlight, LUM), 0.0, 1.0);
  if (mode == 4) { o = vec4(decor(grey, light, colour, tinted, target.w, false), 1.0); return; }
  bool isWall = abs(flatN.z) < 0.64;
  o = vec4(isWall ? decor(grey, light, wall, wallTinted, target.y, true) : decor(grey, light, ground, groundTinted, target.z, false), 1.0);
}`;

/** Les deux packs gris : les nombres de make_pack.py (MODES) et murs.py (use_mode). */
export const PACKS = {
  sombre: { grey: [0.03, 0.3], lift: [0, 1], wall: 0.44, wallGain: [1, 5], murs: 0.75, sols: 0.45, vegetation: 0.6, tintGain: [1, 9], light: 0.6, sky: 0.1 },
  clair: { grey: [0.42, 0.5], lift: [0.45, 0.75], wall: 0.3, wallGain: [0.2, 1], murs: 0.5, sols: 0.8, vegetation: 0.65, tintGain: [0.5, 9], light: 0.85, sky: 0.55 },
};

export const MODE = { origine: 0, peint: 1, decor: 2, uni: 3, vegetation: 4 };
const IDENTITY = new Float32Array([1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]);

const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const unit = (a) => {
  const l = Math.hypot(...a) || 1;
  return a.map((v) => v / l);
};

export const hex = (h) => [1, 3, 5].map((i) => parseInt(h.slice(i, i + 2), 16) / 255);

export class Renderer {
  constructor(canvas) {
    this.canvas = canvas;
    const gl = (this.gl = canvas.getContext("webgl2", { antialias: true, preserveDrawingBuffer: false }));
    if (!gl) throw new Error("WebGL 2 n'est pas disponible");
    const p = (this.program = gl.createProgram());
    for (const [type, src] of [[gl.VERTEX_SHADER, VERT], [gl.FRAGMENT_SHADER, FRAG]]) {
      const s = gl.createShader(type);
      gl.shaderSource(s, src);
      gl.compileShader(s);
      if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(s));
      gl.attachShader(p, s);
    }
    gl.linkProgram(p);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(p));
    this.u = {};
    for (const n of ["view", "proj", "tex", "mode", "eye", "colour", "wall", "ground", "mean", "lightMean", "greyRange", "lift", "wallGain", "tintGain", "target", "tinted", "wallTinted", "groundTinted"])
      this.u[n] = gl.getUniformLocation(p, n);
    this.items = [];
    this.textures = new Map();
    this.grey = this.solid(new Uint8Array([128, 128, 128, 255]));
    this.camera = { target: [0, 0, 0], distance: 5, yaw: 0.8, pitch: 0.35, far: 100 };
    this.colours = { wall: null, ground: null };
    this.original = false;
    this.pack = PACKS.sombre;
    new ResizeObserver(() => this.redraw()).observe(canvas);
    this.controls();
  }

  solid(rgba) {
    const gl = this.gl;
    const texture = gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D, texture);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, 1, 1, 0, gl.RGBA, gl.UNSIGNED_BYTE, rgba);
    return { texture, mean: 0.5 };
  }

  /** Une texture par nom, gardee jusqu'au prochain clear() ; `load` rend son image. */
  texture(name, load) {
    if (!name) return this.grey;
    let t = this.textures.get(name);
    if (t) return t;
    t = { ...this.grey, own: false };
    this.textures.set(name, t);
    const era = this.textures;
    load().then(
      (img) => {
        if (this.textures !== era) return;
        const gl = this.gl;
        t.texture = gl.createTexture();
        t.own = true;
        gl.bindTexture(gl.TEXTURE_2D, t.texture);
        gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false);
        gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, img);
        gl.generateMipmap(gl.TEXTURE_2D);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);
        t.mean = meanLight(img);
        this.redraw();
      },
      () => {},
    );
    return t;
  }

  clear() {
    const gl = this.gl;
    for (const i of this.items) {
      gl.deleteVertexArray(i.vao);
      for (const b of i.buffers) gl.deleteBuffer(b);
    }
    for (const t of this.textures.values()) if (t.own) gl.deleteTexture(t.texture);
    this.items = [];
    this.textures = new Map();
    this.redraw();
  }

  /** Un morceau : { position, normal?, uv?, light?, index?, places?, texture, kind, mode }. */
  add(m) {
    const gl = this.gl;
    const vao = gl.createVertexArray();
    const buffers = [];
    gl.bindVertexArray(vao);
    const attribute = (loc, data, size) => {
      const b = gl.createBuffer();
      buffers.push(b);
      gl.bindBuffer(gl.ARRAY_BUFFER, b);
      gl.bufferData(gl.ARRAY_BUFFER, data, gl.STATIC_DRAW);
      gl.enableVertexAttribArray(loc);
      gl.vertexAttribPointer(loc, size, gl.FLOAT, false, 0, 0);
    };
    attribute(0, m.position, 3);
    if (m.normal) attribute(1, m.normal, 3);
    if (m.uv) attribute(2, m.uv, 2);
    if (m.light) attribute(3, m.light, 3);
    const places = m.places ?? IDENTITY;
    const b = gl.createBuffer();
    buffers.push(b);
    gl.bindBuffer(gl.ARRAY_BUFFER, b);
    gl.bufferData(gl.ARRAY_BUFFER, places, gl.STATIC_DRAW);
    for (let c = 0; c < 4; c++) {
      gl.enableVertexAttribArray(4 + c);
      gl.vertexAttribPointer(4 + c, 4, gl.FLOAT, false, 64, 16 * c);
      gl.vertexAttribDivisor(4 + c, 1);
    }
    if (m.index) {
      const e = gl.createBuffer();
      buffers.push(e);
      gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, e);
      gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint32Array(m.index), gl.STATIC_DRAW);
    }
    gl.bindVertexArray(null);
    this.items.push({
      vao, buffers, texture: m.texture ?? this.grey, kind: m.kind, mode: m.mode, lit: Boolean(m.light),
      count: m.index ? m.index.length : m.position.length / 3, indexed: Boolean(m.index), places: places.length / 16,
    });
    this.redraw();
  }

  look(target, distance, far) {
    Object.assign(this.camera, { target: [...target], distance, far, yaw: 0.8, pitch: 0.35 });
    this.redraw();
  }

  redraw() {
    if (this.pending) return;
    this.pending = true;
    requestAnimationFrame(() => {
      this.pending = false;
      this.draw();
    });
  }

  axes() {
    const { yaw, pitch } = this.camera;
    const back = [Math.cos(pitch) * Math.cos(yaw), Math.cos(pitch) * Math.sin(yaw), Math.sin(pitch)];
    const right = unit(cross([0, 0, 1], back));
    return { back, right, up: cross(back, right) };
  }

  draw() {
    const { gl, u, canvas, camera: c } = this;
    const w = Math.round(canvas.clientWidth * devicePixelRatio);
    const h = Math.round(canvas.clientHeight * devicePixelRatio);
    if (!w || !h) return;
    if (canvas.width !== w || canvas.height !== h) Object.assign(canvas, { width: w, height: h });
    gl.viewport(0, 0, w, h);
    gl.clearColor(...(this.original ? [0.32, 0.36, 0.42] : [this.pack.sky, this.pack.sky, this.pack.sky]), 1);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    gl.enable(gl.DEPTH_TEST);
    const { back, right, up } = this.axes();
    const eye = c.target.map((v, i) => v + back[i] * c.distance);
    const near = Math.max(c.distance / 200, c.far / 20000);
    const f = 1 / Math.tan(0.5);
    const far = c.far + c.distance;
    gl.useProgram(this.program);
    gl.uniformMatrix4fv(u.proj, false, [(f * h) / w, 0, 0, 0, 0, f, 0, 0, 0, 0, (far + near) / (near - far), -1, 0, 0, (2 * far * near) / (near - far), 0]);
    gl.uniformMatrix4fv(u.view, false, [right[0], up[0], back[0], 0, right[1], up[1], back[1], 0, right[2], up[2], back[2], 0, -dot(right, eye), -dot(up, eye), -dot(back, eye), 1]);
    gl.uniform3fv(u.eye, eye);
    gl.uniform1i(u.tex, 0);
    const k = this.pack;
    gl.uniform2fv(u.greyRange, k.grey);
    gl.uniform2fv(u.lift, k.lift);
    gl.uniform2fv(u.wallGain, k.wallGain);
    gl.uniform2fv(u.tintGain, k.tintGain);
    gl.uniform4f(u.target, k.wall, k.murs, k.sols, k.vegetation);
    gl.uniform1f(u.lightMean, k.light);
    const tint = (kind) => (kind ? this.colours[kind] : null);
    const wall = tint("murs");
    const ground = tint("sols");
    gl.uniform3fv(u.wall, wall ?? [1, 1, 1]);
    gl.uniform3fv(u.ground, ground ?? [1, 1, 1]);
    gl.uniform1i(u.wallTinted, wall ? 1 : 0);
    gl.uniform1i(u.groundTinted, ground ? 1 : 0);
    gl.vertexAttrib3f(1, 0, 0, 0);
    gl.vertexAttrib2f(2, 0, 0);
    for (const i of this.items) {
      if (this.original && i.kind === "bords") continue;
      const own = tint(i.kind);
      const mode = this.original ? MODE.origine : i.mode;
      if (!i.lit) gl.vertexAttrib3f(3, 1, 1, 1);
      gl.bindTexture(gl.TEXTURE_2D, i.texture.texture);
      gl.uniform1i(u.mode, mode);
      gl.uniform1f(u.mean, k.grey[0] + k.grey[1] * i.texture.mean);
      gl.uniform3fv(u.colour, own ?? [1, 1, 1]);
      gl.uniform1i(u.tinted, own ? 1 : 0);
      gl.bindVertexArray(i.vao);
      if (i.indexed) gl.drawElementsInstanced(gl.TRIANGLES, i.count, gl.UNSIGNED_INT, 0, i.places);
      else gl.drawArraysInstanced(gl.TRIANGLES, 0, i.count, i.places);
    }
    gl.bindVertexArray(null);
  }

  turn(yaw, pitch) {
    this.camera.yaw += yaw;
    this.camera.pitch = Math.max(-1.5, Math.min(1.5, this.camera.pitch + pitch));
    this.redraw();
  }
  zoom(factor) {
    this.camera.distance = Math.max(0.05, Math.min(this.camera.far * 2, this.camera.distance * factor));
    this.redraw();
  }
  pan(x, y) {
    const { right, up } = this.axes();
    const s = this.camera.distance / this.canvas.clientHeight;
    this.camera.target = this.camera.target.map((v, i) => v + (-right[i] * x + up[i] * y) * s);
    this.redraw();
  }

  controls() {
    const el = this.canvas;
    let last = null;
    el.addEventListener("contextmenu", (e) => e.preventDefault());
    el.addEventListener("pointerdown", (e) => {
      last = [e.clientX, e.clientY];
      el.setPointerCapture(e.pointerId);
    });
    el.addEventListener("pointermove", (e) => {
      if (!last) return;
      const [dx, dy] = [e.clientX - last[0], e.clientY - last[1]];
      last = [e.clientX, e.clientY];
      if (e.shiftKey || e.buttons & 6) this.pan(dx, dy);
      else this.turn(-dx * 0.008, dy * 0.008);
    });
    for (const n of ["pointerup", "pointercancel"]) el.addEventListener(n, () => (last = null));
    el.addEventListener("wheel", (e) => {
      e.preventDefault();
      this.zoom(Math.exp(Math.sign(e.deltaY) * 0.12));
    }, { passive: false });
    el.addEventListener("keydown", (e) => {
      const keys = {
        ArrowLeft: () => this.turn(-0.1, 0), ArrowRight: () => this.turn(0.1, 0),
        ArrowUp: () => this.turn(0, 0.1), ArrowDown: () => this.turn(0, -0.1),
        "+": () => this.zoom(0.88), "=": () => this.zoom(0.88), "-": () => this.zoom(1.14),
      };
      if (!keys[e.key]) return;
      e.preventDefault();
      keys[e.key]();
    });
  }
}

const probe = new OffscreenCanvas(16, 16).getContext("2d", { willReadFrequently: true });

/** La clarte moyenne d'une texture (0 a 1), avant le gris du pack. */
export function meanLight(img) {
  probe.clearRect(0, 0, 16, 16);
  probe.drawImage(img, 0, 0, 16, 16);
  const d = probe.getImageData(0, 0, 16, 16).data;
  let sum = 0, weight = 0;
  for (let i = 0; i < d.length; i += 4) {
    sum += (0.299 * d[i] + 0.587 * d[i + 1] + 0.114 * d[i + 2]) * d[i + 3];
    weight += d[i + 3];
  }
  return (weight ? sum / weight : 0) / 255;
}
