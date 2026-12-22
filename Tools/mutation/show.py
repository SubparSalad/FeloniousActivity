import sys, collections
sys.path.insert(0, '/tmp/mut/tool')
from lib import Run
d = sys.argv[1]; flt = sys.argv[2] if len(sys.argv) > 2 else ''; kinds = set(sys.argv[3].split(',')) if len(sys.argv) > 3 and sys.argv[3] else None
r = Run(d)
rows = []
for m in r.m:
    if flt not in m['file'] + ':' + m['func']: continue
    if kinds and m['kind'] not in kinds: continue
    st = r.result.get(m['id'], {}).get('state', 'S')
    if st == 'K': continue
    reach = r.reach.get(m['id'])
    why = 'UNREACHED' if reach is None else ('same' if not any(reach.values()) else 'LIVE')
    rows.append((m, why, len(reach or {})))
if '-c' in sys.argv:
    c = collections.Counter((m['kind'], w) for m, w, _ in rows)
    for k, v in sorted(c.items()): print(k, v)
    c = collections.Counter((m['file'].split('/')[-1], w) for m, w, _ in rows)
    for k, v in sorted(c.items()): print(k, v)
else:
    for m, w, n in rows:
        print(f"{m['id']}\t{w}({n})\t{m['file'].split('/')[-1]}:{m['line']} {m['func'].split('::')[-1]}\t{m['kind']}: {m['before'][:110]}  =>  {m['after'][:90]}")
