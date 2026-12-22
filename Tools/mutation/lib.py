import json, os, subprocess, collections
class Run:
    def __init__(self, d, tree='/tmp/mut/tree/FeloniousSim'):
        self.d = d
        self.m = json.load(open(f'{tree}/mutants.json')) if not os.path.exists(f'{d}/mutants.json') else json.load(open(f'{d}/mutants.json'))
        self.time = {}; self.reach = collections.defaultdict(dict); self.asserts = {}
        self.names = {}
        for l in open(f'{d}/tests.txt'):
            i, n = l.rstrip('\n').split('\t'); self.names[int(i)] = n
        for l in open(f'{d}/trace.txt'):
            k, rest = l.rstrip('\n').split('\t', 1)
            if k == 'T':
                i, t, a, b = rest.split('\t'); self.time[int(i)] = float(t)
                assert a == '0' and b == '0', ('baseline failure', l)
            elif k == 'R':
                p = rest.split(' '); i = int(p[0])
                for x in p[1:]:
                    self.reach[int(x.rstrip('+'))][i] = x.endswith('+')
            elif k == 'A':
                p = rest.split(' '); self.asserts[int(p[0])] = p[1:]
        self.result = {}
        for f in sorted(os.listdir(d)):
            if f.startswith('result') and f.count('.') == 1 and f.endswith('.txt'):
                for l in open(f'{d}/{f}'):
                    mid, st, failed, crashes, ass = l.rstrip('\n').split('\t')
                    r = self.result.setdefault(int(mid), dict(state='S', failed=set(), crashes=[], asserts=set(), stages=[]))
                    r['stages'].append(f)
                    if st == 'K': r['state'] = 'K'
                    r['failed'] |= {int(x) for x in failed.split()}
                    r['crashes'] += crashes.split()
                    r['asserts'] |= set(ass.split())
    def write_times(self):
        with open(f'{self.d}/times.txt', 'w') as o:
            for i in range(max(self.time) + 1): o.write(f'{self.time.get(i, 1.0)}\n')
    def plan(self, ids, lo, hi, name):
        n = 0
        with open(f'{self.d}/{name}', 'w') as o:
            jobs = []
            for i in ids:
                t = [x for x, inf in self.reach.get(i, {}).items() if inf and lo <= self.time[x] < hi]
                t.sort(key=lambda x: self.time[x])
                if t: jobs.append((sum(self.time[x] for x in t), i, t))
            jobs.sort(reverse=True)
            for s, i, t in jobs:
                o.write(f'{i} 0 ' + ' '.join(map(str, t)) + '\n'); n += 1
        return n, sum(j[0] for j in jobs)
