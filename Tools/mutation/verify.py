"""Apply chosen mutations to the real text of a pristine copy, build that one file the ordinary way,
link it with ordinary objects and run the ordinary suite. Checks the switchable-mutant harness itself."""
import sys, os, json, random, subprocess, shutil, concurrent.futures as cf
sys.path.insert(0, '/tmp/mut/tool')
from lib import Run
d, base, count, seed = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
SIM = '/tmp/mut/pristine/FeloniousSim'
r = Run(d)
rng = random.Random(seed)
def state(m): return r.result.get(m['id'], {}).get('state', 'S')
live = [m for m in r.m if state(m) == 'S' and m['id'] in r.reach and any(r.reach[m['id']].values())]
dead = [m for m in r.m if state(m) == 'K']
pick = rng.sample(live, count // 2) + rng.sample(dead, count - count // 2)
objs = [f'{base}/{f}' for f in sorted(os.listdir(base)) if f.endswith('.o') and f != 'TestMain.o']
order = "PlantModelTests SaveTests HeatModelTests HeatSaveTests ProductSaveTests EconomyModelTests EconomySaveTests CraftModelTests LaunderingModelTests RegularsModelTests CaseModelTests HallwayModelTests SkillModelTests CrewModelTests SessionLogTests WeekPlaythroughTests".split()
def text(m):
    a = m['after']
    if a == '(nothing)': return ''
    if a == 'return {}': return 'return {}'
    if m['kind'] == 'constant' and (' + 1' in a or ' - 1' in a or ' x2' in a or ' /2' in a): return '(' + a.replace(' x2', ' * 2').replace(' /2', ' / 2') + ')'
    if m['kind'] == 'constant' and m['before'].rstrip('0123456789.').endswith('') and m['before'][-1:] in 'fF' and a[-1:] not in 'fF': 
        return (a if '.' in a else a + '.') + 'f'
    if '(no step)' in a: return a.replace('(no step)', '').strip()
    if m['kind'] in ('arithmetic', 'drop-term', 'boundary', 'drop-guard'): return '(' + a + ')' if m['before'].find('=') < 0 or m['kind'] == 'boundary' else a
    return a
def one(m):
    w = f'/tmp/mut/verify/{m["id"]}'; os.makedirs(w, exist_ok=True)
    src = open(f'{SIM}/{m["file"]}', 'rb').read()
    new = src[:m['start']] + text(m).encode() + src[m['end']:]
    name = os.path.basename(m['file'])
    # compile beside the original so relative includes work
    p = f'{SIM}/{os.path.dirname(m["file"])}/_mut_{m["id"]}_{name}'
    open(p, 'wb').write(new)
    stem = name[:-4]
    try:
        c = subprocess.run(['g++', '-std=c++20', '-O2', '-w', '-fno-exceptions', '-fno-rtti', '-I', f'{SIM}/Source/FeloniousSim/Public', '-I', f'{SIM}/Tests', '-c', p, '-o', f'{w}/{stem}.o'], capture_output=True, text=True)
    finally:
        os.remove(p)
    if c.returncode: return m, 'nocompile', c.stderr[:300]
    mods = [o for o in objs if not o.endswith('Tests.o') and os.path.basename(o) not in (f'{stem}.o', 'runner.o')]
    c = subprocess.run(['g++', *mods, f'{w}/{stem}.o', *[f'{base}/{t}.o' for t in order], f'{base}/runner.o', '-o', f'{w}/t'], capture_output=True, text=True)
    if c.returncode: return m, 'nolink', c.stderr[:300]
    tests = sorted((t for t in r.time if r.time[t] < 0.5), key=lambda t: r.time[t])
    open(f'{w}/plan', 'w').write('-2 0 ' + ' '.join(map(str, tests)) + '\n')
    subprocess.run([f'{w}/t', 'run', f'{w}/plan', f'{w}/out', '1', 'first', f'{d}/times.txt'], env=dict(os.environ, SIM_REPO_ROOT='/home/user/feloniousactivity'))
    out = open(f'{w}/out').read().split('\t')
    shutil.rmtree(w)
    return m, out[1], out[2].strip() + ' ' + out[3].strip()
agree = dis = other = 0
with cf.ThreadPoolExecutor(4) as ex:
    for m, got, extra in ex.map(one, pick):
        want = state(m)
        if got not in 'KS': other += 1; print('??', m['id'], got, m['kind'], m['before'][:70], '=>', m['after'][:60], extra[:200].replace('\n', ' '))
        elif got == want: agree += 1
        else: dis += 1; print('DISAGREE', m['id'], 'harness', want, 'real', got, extra, m['kind'], m['before'][:80], '=>', m['after'][:60])
print(f'{agree} agree, {dis} disagree, {other} not comparable')
