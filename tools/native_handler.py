"""Read a native's handler in the game executable, offline: the research agent's main tool (docs/forschungsagent.md).

    python -I tools/native_handler.py NAME|0xID|0xRVA [--max N] [--depth D]
        The handler's code, disassembled up to its return (N instructions at most, 160 by default). Calls into another
        native's handler are named, strings the code loads are shown, and with --depth 1 each called function is
        disassembled too (shorter).
    python -I tools/native_handler.py --similar NAME|0xID
        Every native whose handler calls one of the same engine functions (directly or one call deeper), with its name
        and confidence: a native that works on the same thing as a named one is often its getter, setter or sibling.
    python -I tools/native_handler.py --callers 0xRVA
        Every native whose handler calls the function at RVA.

The executable is GAME (default: ../../game/game_scarlett_master.exe from the repo, or --exe PATH); the native table is
data/natives-<build>.json. Build 1.0.2.1 only: the script refuses an executable whose PE timestamp doesn't match the
table. Nothing here runs or changes the game. The call index is cached in %TEMP%/luz-native-calls-<build>.json.
"""
import argparse
import json
import os
import pathlib
import string
import sys

import capstone
import pefile

ROOT = pathlib.Path(__file__).resolve().parent.parent
DEFAULT_EXE = ROOT.parent.parent / 'game' / 'game_scarlett_master.exe'


class Game:
    def __init__(self, exe):
        self.pe = pefile.PE(str(exe), fast_load=True)
        self.data = pathlib.Path(exe).read_bytes()
        self.build = self.pe.FILE_HEADER.TimeDateStamp
        table = ROOT / 'data' / f'natives-{self.build}.json'
        if not table.exists():
            sys.exit(f'no native table for build {self.build} ({table.name}): wrong executable?')
        raw = json.loads(table.read_text(encoding='utf-8'))['natives']
        items = raw.items() if isinstance(raw, dict) else raw
        self.natives = {name: v for name, v in items}
        self.by_rva = {}
        for name, v in self.natives.items():
            if v.get('rva'):
                self.by_rva.setdefault(int(v['rva'], 16), []).append(name)
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.cs.detail = True
        text = next(s for s in self.pe.sections if s.Name.rstrip(b'\0') == b'.text')
        self.text_lo, self.text_hi = text.VirtualAddress, text.VirtualAddress + text.Misc_VirtualSize

    def bytes_at(self, rva, n):
        try:
            off = self.pe.get_offset_from_rva(rva)
        except pefile.PEFormatError:
            return b''
        return self.data[off:off + n]

    def find(self, key):
        """NAME, 0xID or 0xRVA -> (label, rva)."""
        if key in self.natives:
            return key, int(self.natives[key]['rva'], 16)
        upper = key.upper()
        if upper in self.natives:
            return upper, int(self.natives[upper]['rva'], 16)
        if key.lower().startswith('0x'):
            n = int(key, 16)
            for name, v in self.natives.items():
                if int(v['id'], 16) == n:
                    return name, int(v['rva'], 16)
            if self.text_lo <= n < self.text_hi:
                return key, n
        sys.exit(f'{key}: not a native name, id or code address')

    def string_at(self, rva):
        """A printable ASCII or UTF-16 string at RVA, or None."""
        b = self.bytes_at(rva, 96)
        if not b:
            return None
        ok = set(string.printable.encode()) - set(b'\x0b\x0c')
        a = b.split(b'\0', 1)[0]
        if len(a) >= 4 and all(c in ok for c in a):
            return a.decode('ascii')
        w = b[0::2].split(b'\0', 1)[0]
        if len(w) >= 4 and all(c in ok for c in w) and all(c == 0 for c in b[1:2 * len(w):2]):
            return 'L' + w.decode('ascii')
        return None

    def name_of(self, rva):
        names = self.by_rva.get(rva)
        return ' / '.join(names) if names else None

    def code(self, rva, limit):
        """The instructions from RVA up to the first ret (or LIMIT), following one jmp thunk at the start."""
        out = []
        for ins in self.cs.disasm(self.bytes_at(rva, limit * 15), rva):
            out.append(ins)
            if ins.mnemonic in ('ret', 'int3') or len(out) >= limit:
                break
            if ins.mnemonic == 'jmp' and len(out) == 1 and self.target(ins) is not None:
                return self.code(self.target(ins), limit)
        return out

    @staticmethod
    def target(ins):
        """A direct call or jump target, or None."""
        if ins.mnemonic in ('call', 'jmp') and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
            return ins.operands[0].imm
        return None

    @staticmethod
    def rip_ref(ins):
        for op in ins.operands:
            if op.type == capstone.x86.X86_OP_MEM and op.mem.base == capstone.x86.X86_REG_RIP:
                return ins.address + ins.size + op.mem.disp
        return None

    def show(self, rva, limit, depth, indent=''):
        for ins in self.code(rva, limit):
            note = ''
            t = self.target(ins)
            if t is not None:
                n = self.name_of(t)
                note = f'  ; native {n}' if n else ''
            r = self.rip_ref(ins)
            if r is not None:
                s = self.string_at(r)
                n = self.name_of(r)
                note = f'  ; "{s}"' if s else (f'  ; native {n}' if n else f'  ; [{r:#x}]')
            print(f'{indent}{ins.address:08X}  {ins.mnemonic:6} {ins.op_str}{note}')
            if depth > 0 and ins.mnemonic == 'call' and t is not None and not self.name_of(t):
                print(f'{indent}    -> {t:08X}')
                self.show(t, max(24, limit // 4), depth - 1, indent + '    ')

    def call_index(self):
        """{native name: [direct call targets in its handler]}, cached."""
        cache = pathlib.Path(os.environ.get('TEMP', '/tmp')) / f'luz-native-calls-v2-{self.build}.json'
        if cache.exists():
            return json.loads(cache.read_text())
        index = {}
        calls_of = {}

        def calls(rva, limit):
            if rva not in calls_of:
                cs = {self.target(i) for i in self.code(rva, limit) if i.mnemonic == 'call'}
                calls_of[rva] = {c for c in cs if c is not None and self.text_lo <= c < self.text_hi}
            return calls_of[rva]

        for name, v in self.natives.items():
            if not v.get('rva'):
                continue
            first = calls(int(v['rva'], 16), 120)
            second = set().union(*(calls(c, 200) for c in first)) if first else set()
            index[name] = sorted(first | second)
        cache.write_text(json.dumps(index))
        return index


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('key', nargs='?')
    ap.add_argument('--exe', default=str(DEFAULT_EXE))
    ap.add_argument('--max', type=int, default=160)
    ap.add_argument('--depth', type=int, default=0)
    ap.add_argument('--similar')
    ap.add_argument('--callers')
    a = ap.parse_args()
    g = Game(a.exe)
    if a.similar or a.callers:
        index = g.call_index()
        counts = {}
        for calls in index.values():
            for c in calls:
                counts[c] = counts.get(c, 0) + 1
        if a.callers:
            want = {int(a.callers, 16)}
        else:
            name, _ = g.find(a.similar)
            # Shared helpers (called by many handlers: argument readers, allocators) say nothing; keep the rare ones.
            want = {c for c in index.get(name, []) if counts[c] <= 40}
            print(f'{name}: {len(want)} engine functions called by few handlers: ' + ' '.join(f'{c:08X}' for c in sorted(want)))
        for other, calls in sorted(index.items()):
            shared = want.intersection(calls)
            if shared and other != (None if a.callers else name):
                v = g.natives[other]
                print(f'{v["confidence"]:22} {other:60} {v["namespace"]:10} via ' + ' '.join(f'{c:08X}' for c in sorted(shared)))
        return
    if not a.key:
        ap.error('give a native name, id or address')
    label, rva = g.find(a.key)
    v = g.natives.get(label)
    if v:
        print(f'{label}  id {v["id"]}  {v["namespace"]}  handler {rva:08X}  args {v["args"]} {v.get("params")} '
              f'ret {v.get("ret")}  {v["confidence"]}')
    g.show(rva, a.max, a.depth)


if __name__ == '__main__':
    main()
