import sys, subprocess, time, os
sys.path.insert(0, '/tmp/mut/tool')
from lib import Run
d, lo, hi, name = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), sys.argv[4]
binary = sys.argv[5] if len(sys.argv) > 5 else '/tmp/mut/obj/sim-tests'
only = sys.argv[6] if len(sys.argv) > 6 else None
r = Run(d); r.write_times()
ids = [m['id'] for m in r.m if r.result.get(m['id'], {}).get('state', 'S') != 'K' and (only is None or only in m['file'])]
n, cost = r.plan(ids, lo, hi, f'plan-{name}.txt')
print(f'{n} breaks to run, at most {cost:.0f} s of tests', flush=True)
t = time.time()
subprocess.run([binary, 'run', f'{d}/plan-{name}.txt', f'{d}/result-{name}.txt', '4', 'first', f'{d}/times.txt'], check=True)
r = Run(d)
k = sum(1 for m in r.m if r.result.get(m['id'], {}).get('state') == 'K')
unreached = sum(1 for m in r.m if m['id'] not in r.reach)
noinf = sum(1 for m in r.m if m['id'] in r.reach and not any(r.reach[m['id']].values()))
print(f'{time.time()-t:.0f} s: {k} noticed of {len(r.m)}; {unreached} never reached; {noinf} reached but never different; {len(r.m)-k-unreached-noinf} different and unnoticed so far')
