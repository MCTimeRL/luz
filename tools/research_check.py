"""Check the research agent's files (docs/research/agent/README.md): every line parses, every field is valid, ids are in
order, natives exist in the table. Exit 1 on any problem.

    python -I tools/research_check.py            check, and count findings by status and confidence
    python -I tools/research_check.py --open     also list the open findings, for the review
"""
import json
import pathlib
import re
import sys
from collections import Counter

ROOT = pathlib.Path(__file__).resolve().parent.parent
DIR = ROOT / 'docs' / 'research' / 'agent'
TABLE = ROOT / 'data' / 'natives-1794606036.json'

KINDS = {'name', 'rename', 'params', 'behaviour', 'engine', 'feature', 'correction'}
CONF = {'inferred-low', 'inferred-medium', 'inferred-high', 'needs-live', 'verified-live'}
STATUS = {'open', 'accepted', 'rejected', 'applied'}
RISK = {'read', 'state', 'save', 'crash'}
PARAM = {'int', 'uint', 'float', 'bool', 'entity', 'vector3', 'any', 'hash64', 'string', 'ptr'}  # the table's, plus three
NAME = re.compile(r'^[A-Z_][A-Z0-9_]*$')
NID = re.compile(r'^0x[0-9A-F]{16}$')


def lines(path):
    if not path.exists():
        return []
    out = []
    for n, raw in enumerate(path.read_text(encoding='utf-8').splitlines(), 1):
        if raw.strip():
            out.append((n, raw))
    return out


def main():
    problems = []
    raw = json.loads(TABLE.read_text(encoding='utf-8'))['natives']
    items = raw.items() if isinstance(raw, dict) else raw
    ids = {int(v['id'], 16): name for name, v in items}
    # Every name a native goes by: the table's, and the merged names and aliases (tools/merge_names.py).
    known = {i: {n} for i, n in ids.items()}
    names_file = ROOT / 'data' / 'natives-names-1794606036.json'
    if names_file.exists():
        for h, e in json.loads(names_file.read_text(encoding='utf-8'))['natives'].items():
            s = known.setdefault(int(h, 16), set())
            s.update([e['name']] if 'name' in e else [])
            s.update(e.get('aliases', []))
    owner = {n: i for i, s in known.items() for n in s}
    names = set(owner)

    findings = []
    for n, text in lines(DIR / 'findings.jsonl'):
        where = f'findings.jsonl:{n}'
        try:
            f = json.loads(text)
        except json.JSONDecodeError as e:
            problems.append(f'{where}: not JSON ({e})')
            continue
        want = f'F{len(findings) + 1:04d}'
        if f.get('id') != want:
            problems.append(f'{where}: id {f.get("id")!r}, expected {want}')
        if f.get('kind') not in KINDS:
            problems.append(f'{where}: kind {f.get("kind")!r}')
        if f.get('confidence') not in CONF:
            problems.append(f'{where}: confidence {f.get("confidence")!r}')
        if f.get('status') not in STATUS:
            problems.append(f'{where}: status {f.get("status")!r}')
        if not re.match(r'^\d{4}-\d{2}-\d{2}$', str(f.get('date', ''))):
            problems.append(f'{where}: date {f.get("date")!r}')
        ev = f.get('evidence')
        if not isinstance(ev, list) or not ev or not all(isinstance(e, str) and e.strip() for e in ev):
            problems.append(f'{where}: evidence must be a list of at least one line')
        nat = f.get('native')
        if f.get('kind') in ('name', 'rename', 'params', 'behaviour'):
            if not isinstance(nat, str) or not NID.match(nat):
                problems.append(f'{where}: native must be 0x + 16 upper-case hex digits, got {nat!r}')
            elif int(nat, 16) not in ids:
                problems.append(f'{where}: native {nat} is not in {TABLE.name}')
            elif f.get('current') not in known.get(int(nat, 16), ()):
                problems.append(f'{where}: current {f.get("current")!r} is none of its names '
                                f'({", ".join(sorted(known.get(int(nat, 16), ())))})')
        if f.get('kind') in ('name', 'rename'):
            p = f.get('proposed')
            if not isinstance(p, str) or not NAME.match(p):
                problems.append(f'{where}: proposed must be UPPER_SNAKE, got {p!r}')
            elif p in names and (nat is None or owner[p] != int(nat, 16)):
                problems.append(f'{where}: proposed name {p} is already another native\'s')
        if f.get('params') is not None:
            ps = f['params']
            if not isinstance(ps, list) or not all(x in PARAM for x in ps):
                problems.append(f'{where}: params must be a list of {sorted(PARAM)}')
        if f.get('kind') == 'correction' and not f.get('supersedes'):
            problems.append(f'{where}: a correction names the finding it corrects in supersedes')
        if f.get('confidence') == 'verified-live' and not f.get('live_test'):
            problems.append(f'{where}: verified-live needs the live_test that verified it')
        findings.append(f)

    tests = []
    for n, text in lines(DIR / 'live-tests.jsonl'):
        where = f'live-tests.jsonl:{n}'
        try:
            t = json.loads(text)
        except json.JSONDecodeError as e:
            problems.append(f'{where}: not JSON ({e})')
            continue
        want = f'T{len(tests) + 1:04d}'
        if t.get('id') != want:
            problems.append(f'{where}: id {t.get("id")!r}, expected {want}')
        if t.get('risk') not in RISK:
            problems.append(f'{where}: risk {t.get("risk")!r}')
        if not isinstance(t.get('console'), list) or not t['console']:
            problems.append(f'{where}: console must list at least one line')
        if not t.get('expect'):
            problems.append(f'{where}: expect is missing')
        tests.append(t)

    known_f = {f.get('id') for f in findings}
    known_t = {t.get('id') for t in tests}
    for f in findings:
        if f.get('live_test') and f['live_test'] not in known_t:
            problems.append(f'{f.get("id")}: live_test {f["live_test"]} does not exist')
        if f.get('supersedes') and f['supersedes'] not in known_f:
            problems.append(f'{f.get("id")}: supersedes {f["supersedes"]}, which does not exist')
    for t in tests:
        for fid in t.get('findings') or []:
            if fid not in known_f:
                problems.append(f'{t.get("id")}: finding {fid} does not exist')

    print(f'{len(findings)} findings: ' + ', '.join(f'{k} {v}' for k, v in Counter(f.get('status') for f in findings).items()))
    print('  by confidence: ' + ', '.join(f'{k} {v}' for k, v in Counter(f.get('confidence') for f in findings).items()))
    print(f'{len(tests)} live tests: ' + ', '.join(f'{k} {v}' for k, v in Counter(t.get('risk') for t in tests).items()))
    if '--open' in sys.argv:
        for f in findings:
            if f.get('status') == 'open':
                print(f'  {f["id"]} {f.get("kind"):9} {f.get("confidence"):16} {f.get("current") or ""} -> '
                      f'{f.get("proposed") or ""}  {f.get("use") or ""}')
    for p in problems:
        print('PROBLEM ' + p)
    sys.exit(1 if problems else 0)


if __name__ == '__main__':
    main()
