"""Builds data/natives-names-1794606036.json: names, aliases and parameter names for every native in our table, merged
from the public lists for the same build (Xbox Series 1.0.2.1). tools/gen_natives.py reads it on top of the table.

    python -I tools/merge_names.py DOWNLOAD_DIR

DOWNLOAD_DIR holds the lists as downloaded (never run from there):
    ragetools.json  https://raw.githubusercontent.com/ragetools/vi-natives/dist/natives.json
    vise.json       https://raw.githubusercontent.com/letilav0/VISE/main/profiles/natives.1.0.2.1.json   (MIT)
    nothgm.tsv      https://raw.githubusercontent.com/NotHGM/gta6-hash-database/main/data/natives/natives.tsv  (MIT)

Rules:
- A native we have named keeps its name (plugins call it by that name). Every other name the lists give it becomes an
  alias: the console, the tracer and the SDK know it under each.
- A native we have as `unnamed` (`_0x<id>`) takes rage.tools' name; `_0x<id>` stays as an alias.
- Only names, aliases, parameter names and confidence are taken: facts about the game. Descriptions are not copied
  (rage.tools has no licence for them); `url` points to each native's page there.
- A name is used once only: a name that is already another native's (name or earlier alias) is skipped for this one.
"""
import csv
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
TABLE = ROOT / "data" / "natives-1794606036.json"
OUT = ROOT / "data" / "natives-names-1794606036.json"
IDENT = re.compile(r"^[A-Z_][A-Z0-9_]*$")
KEYWORDS = {"DELETE", "NEW", "DEFAULT", "CONST", "AUTO", "REGISTER", "CASE", "BREAK", "INT", "FLOAT", "BOOL"}


def ok(name):
    return bool(name) and bool(IDENT.match(name)) and name not in KEYWORDS and not name.startswith("__")


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    src = pathlib.Path(argv[1])
    ours = json.loads(TABLE.read_text(encoding="utf-8"))["natives"]
    rt = json.loads((src / "ragetools.json").read_text(encoding="utf-8"))
    vise = json.loads((src / "vise.json").read_text(encoding="utf-8"))["natives"]
    with open(src / "nothgm.tsv", encoding="utf-8") as f:
        hgm = list(csv.DictReader(f, delimiter="\t"))

    rt_by = {}
    for ns, d in rt.items():
        for h, e in d.items():
            rt_by[int(h, 16)] = (ns, e)
    vise_by = {int(e["hash"], 16): e["name"].split("::")[-1] for e in vise}
    hgm_by = {int(r["hash"], 16): [n.strip() for n in r["names"].split("|") if n.strip()] for r in hgm}

    taken = set(ours)  # our own names first: nothing may shadow them
    out = {}
    stats = {"renamed": 0, "aliases": 0, "param_names": 0, "skipped_taken": 0}
    # Ours named first, then the unnamed ones, so a rename never takes a name an existing native already holds.
    order = sorted(ours.items(), key=lambda kv: (kv[1]["confidence"] == "unnamed", kv[0]))
    for name, v in order:
        nid = int(v["id"], 16)
        ns, e = rt_by.get(nid, (None, None))
        entry = {"id": v["id"]}
        primary = name
        if v["confidence"] == "unnamed" and e and ok(e["name"]):
            if e["name"] not in taken:
                primary = e["name"]
                taken.add(primary)
                entry["name"] = primary
                entry["namespace"] = ns  # out of _UNNAMED into its own; _UNNAMED keeps the old name
                entry["old_name"] = name
                entry["confidence"] = e["confidence"]
                stats["renamed"] += 1
            else:
                stats["skipped_taken"] += 1
        names = []
        if e:
            names += [e["name"]] + list(e.get("aliases") or [])
        names += [vise_by.get(nid, "")] + hgm_by.get(nid, [])
        aliases = []
        for a in names:
            if ok(a) and a != primary and a not in aliases:
                if a in taken:
                    if a != name:
                        stats["skipped_taken"] += 1
                    continue
                taken.add(a)
                aliases.append(a)
        if aliases:
            entry["aliases"] = aliases
            stats["aliases"] += len(aliases)
        if e:
            if v["confidence"] != "unnamed" and e["name"] != name:
                entry["ragetools_name"] = e["name"]
            pn = [p.get("name") or "" for p in e.get("params") or []]
            if len(pn) == len(v["params"]) and all(re.match(r"^[A-Za-z_][A-Za-z0-9_]*$", p) for p in pn) and \
                    any(not re.match(r"^p\d+$", p) for p in pn):
                entry["param_names"] = pn
                stats["param_names"] += 1
            entry["ragetools_confidence"] = e["confidence"]
            entry["url"] = f"https://rage.tools/#/gta6/natives/{ns}/{v['id']}"
        out[v["id"]] = entry

    doc = {
        "_about": "Names, aliases and parameter names for data/natives-1794606036.json, merged by tools/merge_names.py "
                  "from ragetools/vi-natives (natives.json, dist branch), letilav0/VISE (profiles/natives.1.0.2.1.json, "
                  "MIT) and NotHGM/gta6-hash-database (data/natives/natives.tsv, MIT). Names only, no descriptions.",
        "build": "game_scarlett_master.exe 1.0.2.1 (PE 1794606036)",
        "stats": stats,
        "natives": out,
    }
    OUT.write_text(json.dumps(doc, indent=1, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")
    print(OUT, stats)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
