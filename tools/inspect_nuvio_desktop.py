"""Read selected installed JVM classes without executing or copying the desktop app.
Standard library only. Output contains schemas and bytecode references, not user data.
Usage: python tools/inspect_nuvio_desktop.py --output docs/desktop-protocol-audit.json
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import zipfile

TARGETS = {
    "streams/StreamParser": {"parse", "toProxyHeaders", "toClientResolve",
        "toClientResolveStream", "toClientResolveRaw", "toClientResolveParsed"},
    "streams/StreamItem": {"getDirectPlaybackUrl", "getPlayableDirectUrl",
        "getTorrentMagnetUri", "getP2pInfoHash", "getP2pFileIdx", "getP2pTrackers"},
    "streams/StreamBehaviorHints": set(),
    "streams/StreamProxyHeaders": set(),
    "streams/StreamClientResolve": set(),
    "streams/StreamClientResolveStream": set(),
    "streams/StreamClientResolveRaw": set(),
    "streams/StreamClientResolveParsed": set(),
    "p2p/P2pStreamRequest": set(),
}

class Reader:
    def __init__(self, data):
        self.data, self.pos = data, 0

    def take(self, size):
        value = self.data[self.pos:self.pos + size]
        if len(value) != size:
            raise ValueError("Truncated class file")
        self.pos += size
        return value

    def number(self, fmt):
        return struct.unpack(fmt, self.take(struct.calcsize(fmt)))[0]

    def u1(self): return self.number(">B")
    def u2(self): return self.number(">H")
    def u4(self): return self.number(">I")


def parse_class(data, selected):
    r = Reader(data)
    if r.u4() != 0xCAFEBABE:
        raise ValueError("Not a JVM class")
    minor, major, count = r.u2(), r.u2(), r.u2()
    cp = [None] * count
    i = 1
    while i < count:
        tag = r.u1()
        if tag == 1:
            value = r.take(r.u2()).decode("utf-8", "replace")
        elif tag in (7, 8, 16, 19, 20):
            value = r.u2()
        elif tag in (9, 10, 11, 12, 17, 18):
            value = (r.u2(), r.u2())
        elif tag == 15:
            value = (r.u1(), r.u2())
        elif tag in (3, 4):
            value = r.take(4).hex()
        elif tag in (5, 6):
            value = r.take(8).hex()
        else:
            raise ValueError("Unsupported pool tag: %s" % tag)
        cp[i] = (tag, value)
        i += 2 if tag in (5, 6) else 1

    def ref(index):
        tag, value = cp[index]
        if tag == 1: return value
        if tag in (7, 8, 16): return ref(value)
        if tag in (9, 10, 11, 12):
            return ref(value[0]) + ("." if tag != 12 else ":") + ref(value[1])
        return str(value)

    def attrs(reader):
        result = {}
        for _ in range(reader.u2()):
            name, size = ref(reader.u2()), reader.u4()
            result[name] = reader.take(size)
        return result

    access, this_class, super_class = r.u2(), r.u2(), r.u2()
    for _ in range(r.u2()): r.u2()
    fields = []
    for _ in range(r.u2()):
        flags, name, desc = r.u2(), ref(r.u2()), ref(r.u2())
        attrs(r)
        if not flags & 0x1000:
            fields.append({"name": name, "descriptor": desc})
    methods = []
    for _ in range(r.u2()):
        flags, name, desc = r.u2(), ref(r.u2()), ref(r.u2())
        attributes = attrs(r)
        if name not in selected or "Code" not in attributes:
            continue
        code_reader = Reader(attributes["Code"])
        code_reader.u2()
        code_reader.u2()
        code = code_reader.take(code_reader.u4())
        methods.append({"name": name, "descriptor": desc,
                        "bytecode_hex": code.hex(), "references": code_refs(code, cp, ref)})
    return {"class": ref(this_class), "jvm_major": major,
            "sha256": hashlib.sha256(data).hexdigest(),
            "fields": fields, "methods": methods}


def code_refs(code, cp, ref):
    """Walk instructions (including switch/wide) so operands aren't mistaken for opcodes."""
    out, pc = [], 0
    one = {0x10, 0x12, 0xbc, 0xa9}
    one.update(range(0x15, 0x1a))
    one.update(range(0x36, 0x3b))
    two = {0x11, 0x13, 0x14, 0x84}
    two.update(range(0x99, 0xa9))
    two.update(range(0xb2, 0xb9))
    two.update({0xbb, 0xbd, 0xc0, 0xc1, 0xc6, 0xc7})
    while pc < len(code):
        start, op = pc, code[pc]
        pc += 1
        if op in (0xaa, 0xab):
            pc += (-pc) % 4
            pc += 4  # default
            if op == 0xaa:
                low, high = struct.unpack_from(">ii", code, pc)
                pc += 8 + 4 * (high - low + 1)
            else:
                pairs = struct.unpack_from(">i", code, pc)[0]
                pc += 4 + 8 * pairs
            continue
        if op == 0xc4:
            pc += 5 if code[pc] == 0x84 else 3
            continue
        size = 1 if op in one else 2 if op in two else 0
        if op in (0xb9, 0xba, 0xc8, 0xc9): size = 4
        if op == 0xc5: size = 3
        if op in (0x12, 0x13, 0x14) or 0xb2 <= op <= 0xb9 or op in (0xbb, 0xbd, 0xc0, 0xc1):
            index = code[pc] if op == 0x12 else struct.unpack_from(">H", code, pc)[0]
            out.append({"offset": start, "opcode": hex(op), "reference": ref(index)})
        pc += size
    if pc != len(code):
        raise ValueError("Instruction boundary exceeds method")
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--installation", type=Path, default=Path(r"C:\Program Files\Nuvio"))
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    jars = sorted((args.installation / "app").glob("composeApp-desktop-*.jar"))
    if len(jars) != 1:
        parser.error("Expected exactly one composeApp desktop JAR")
    jar = jars[0]
    report = {"format": 1, "scope": "Static schema/bytecode inspection; no app execution or account data",
              "jar": jar.name, "jar_sha256": hashlib.sha256(jar.read_bytes()).hexdigest(),
              "classes": []}
    with zipfile.ZipFile(jar) as archive:
        for suffix, methods in TARGETS.items():
            name = "com/nuvio/app/features/" + suffix + ".class"
            report["classes"].append(parse_class(archive.read(name), methods))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2, ensure_ascii=True) + "\n", encoding="utf-8")
    print("Inspected %d classes; report: %s" % (len(report["classes"]), args.output))

if __name__ == "__main__":
    main()
