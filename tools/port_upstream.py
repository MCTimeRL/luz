"""Gives ViceHook code LuzHook's names, after an upstream commit is taken over:

    git cherry-pick -n <upstream sha>        (or copy a file over by hand)
    python -I tools/port_upstream.py [files ...]   (default: every file git shows as changed)

Then build, run tools/test.ps1, and look at the diff: the names are mechanical, where a file lives (mods\\Luz, dev\\)
and what is left out (ViceMenu, Lua) is not. tools/upstream.ps1 lists what upstream has that LuzHook has not looked at.
"""
import pathlib
import re
import subprocess
import sys

SUBS = [
    (r'L"/repos/0x000NULL/vicehook/releases/latest"', 'L"/repos/acuteflower/luzhook/releases/latest"'),
    (r'\bVICEHOOK_BUILDING\b', 'LUZHOOK_BUILDING'),
    (r'"VICEHOOK CONSOLE"', '"LUZHOOK CONSOLE"'),
    (r'\bViceHook\b', 'LuzHook'),
    (r'\bVH_API\b', 'LH_API'),
    (r'\bVH_BLOCK_', 'LH_BLOCK_'),
    (r'\bVhPad\b', 'LhPad'),
    (r'\bvhLog\b', 'lhLog'),
    (r'\bvhDir\(\)', 'lhHome()'),
    (r'\bvhGameBlock\b', 'lhGameBlock'),
    (r'\bvhScriptProgram\b', 'lhScriptProgram'),
    (r'\bvh::', 'lh::'),
    (r'\bnamespace vh\b', 'namespace lh'),
    (r'ViceConsole', 'LuzConsole'),
    (r'ViceTrace', 'LuzTrace'),
    (r'ViceOverlay', 'LuzOverlay'),
    (r'\bmenu/(spawnlist|weaponlist|places|landmarks|storylist|perflist)\.h\b', r'data/lists/\1.h'),
]
KEEP = {'LICENSE', 'NOTICE.md', 'CHANGELOG.md'}


def changed_files():
    out = subprocess.run(['git', 'status', '--porcelain'], capture_output=True, text=True, check=True).stdout
    return [l[3:].strip().strip('"') for l in out.splitlines() if l[:2].strip() not in ('D',)]


def main(files):
    n = 0
    for f in files or changed_files():
        p = pathlib.Path(f)
        if f in KEEP or not p.is_file():
            continue
        try:
            s = p.read_bytes().decode('utf-8')
        except UnicodeDecodeError:
            continue
        t = s
        for a, b in SUBS:
            t = re.sub(a, b, t)
        if t != s:
            p.write_bytes(t.encode('utf-8'))
            n += 1
            print('  ', f)
    print(f'{n} files renamed')


if __name__ == '__main__':
    main(sys.argv[1:])
