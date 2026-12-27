"""Tiny GLB reader/writer for Ratchet's model."""
import json, re, struct
import numpy as np

CT = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
NC = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


def load(path):
    d = open(path, "rb").read()
    n = struct.unpack("<I", d[12:16])[0]
    doc = json.loads(d[20:20 + n])
    off = 20 + n
    bn = struct.unpack("<I", d[off:off + 4])[0]
    return doc, bytearray(d[off + 8:off + 8 + bn])


def view(doc, binary, acc):
    a = doc["accessors"][acc]
    bv = doc["bufferViews"][a["bufferView"]]
    dt = np.dtype(CT[a["componentType"]])
    nc = NC[a["type"]]
    start = bv.get("byteOffset", 0) + a.get("byteOffset", 0)
    stride = bv.get("byteStride", dt.itemsize * nc)
    arr = np.ndarray((a["count"], nc), dt, buffer=binary, offset=start, strides=(stride, dt.itemsize))
    return arr  # writable view into binary


def save(path, doc, binary):
    js = json.dumps(doc, separators=(",", ":"))
    # Les facteurs de couleur ont toujours la meme largeur : le mod les reecrit sur place.
    js = re.sub(r'"baseColorFactor":\[([^\]]*)\]', lambda m: '"baseColorFactor":[%s]' % ",".join(
        "%.5f" % float(v) for v in m[1].split(",")), js).encode()
    js += b" " * (-len(js) % 4)
    binary = bytes(binary) + b"\0" * (-len(binary) % 4)
    total = 12 + 8 + len(js) + 8 + len(binary)
    with open(path, "wb") as f:
        f.write(struct.pack("<4sII", b"glTF", 2, total))
        f.write(struct.pack("<I4s", len(js), b"JSON") + js)
        f.write(struct.pack("<I4s", len(binary), b"BIN\0") + binary)
