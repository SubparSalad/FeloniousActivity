#!/usr/bin/env python3
"""Scratch mutant-schemata generator. Reads a C++ file with libclang and writes a copy in which every
mutation is present but switched off, chosen at run time by a number. Never touches the repository."""
import sys, os, json, re
import clang.cindex as ci
from clang.cindex import CursorKind as K, TypeKind as TK

SIM = sys.argv[1]            # .../Plugins/FeloniousSim (the pristine copy)
OUT = sys.argv[2]            # the mutated tree's Plugins/FeloniousSim
FILES = sys.argv[3].split(',')
SKIPFILE = sys.argv[4] if len(sys.argv) > 4 else None
SKIP = set(json.load(open(SKIPFILE))) if SKIPFILE and os.path.exists(SKIPFILE) else set()

ARGS = ['-std=c++20', '-x', 'c++', '-I', f'{SIM}/Source/FeloniousSim/Public', '-I', f'{SIM}/Tests',
        '-I', f'{SIM}/Source/FeloniousSim/Private', '-resource-dir', '/usr/lib/llvm-18/lib/clang/18']

ARITH = {TK.BOOL, TK.CHAR_U, TK.UCHAR, TK.CHAR_S, TK.SCHAR, TK.USHORT, TK.UINT, TK.ULONG, TK.ULONGLONG, TK.SHORT, TK.INT, TK.LONG, TK.LONGLONG, TK.FLOAT, TK.DOUBLE, TK.LONGDOUBLE}
FLOATS = {TK.FLOAT, TK.DOUBLE, TK.LONGDOUBLE}
RELOPS = {'<': 'MLT', '<=': 'MLE', '>': 'MGT', '>=': 'MGE', '==': 'MEQ', '!=': 'MNE'}
AROPS = {'+': 'MADD', '-': 'MSUB', '*': 'MMUL', '/': 'MDIV', '%': 'MMOD', '^': 'MXOR', '|': 'MBOR', '&': 'MBAND', '<<': 'MSHL', '>>': 'MSHR'}
ASSIGNOPS = {'+=': 'MADDA', '-=': 'MSUBA', '*=': 'MMULA', '/=': 'MDIVA', '^=': 'MXORA', '|=': 'MORA', '&=': 'MANDA'}
SWAPNAME = {'+': '-', '-': '+', '*': '/', '/': '*', '%': '/', '^': '|', '|': '^', '&': '|', '<<': '>>', '>>': '<<'}
SWAPASSIGN = {'+=': '-=', '-=': '+=', '*=': '/=', '/=': '*=', '^=': '|=', '|=': '^=', '&=': '|='}
BOUND = {'<': '<=', '<=': '<', '>': '>=', '>=': '>'}
GUARDS1 = {'Clamp01', 'AtLeast', 'Clamp', 'ClampInt', 'clamp'}
GUARDS2 = {'min', 'max', 'Smaller', 'Larger'}

mutants = []   # dicts

def canon(t):
    return t.get_canonical()

def is_arith(t):
    return canon(t).kind in ARITH

def is_float(t):
    return canon(t).kind in FLOATS

class File:
    def __init__(self, path, rel):
        self.path, self.rel = path, rel
        self.src = open(path, 'rb').read()
        self.ins = {}      # offset -> (list closing, list opening)
        self.rep = []      # (start, end, text)
        self.func = '?'
        self.locals = []
        self.linestart = [0]
        for i, b in enumerate(self.src):
            if b == 10:
                self.linestart.append(i + 1)

    def line(self, off):
        import bisect
        return bisect.bisect_right(self.linestart, off)

    def add(self, kind, start, end, before, after):
        key = f'{self.rel}:{start}:{end}:{kind}:{after}'
        if key in SKIP:
            return -1
        # an operator class name that can never compile at this place
        mid = len(mutants)
        mutants.append(dict(id=mid, file=self.rel, line=self.line(start), start=start, end=end, func=self.func, kind=kind,
                            before=before, after=after, key=key))
        return mid

    def open(self, off, text):
        self.ins.setdefault(off, ([], []))[1].append(text)       # outer first: visited in pre-order
    def close(self, off, text):
        self.ins.setdefault(off, ([], []))[0].insert(0, text)    # inner first: outer was added earlier
    def replace(self, a, b, text):
        self.rep.append((a, b, text))

    def t(self, a, b):
        return self.src[a:b].decode('utf8')

    def render(self):
        rep = sorted(self.rep)
        out = []
        pos = 0
        events = sorted(self.ins)
        import heapq
        offs = sorted(set(events) | {a for a, _, _ in rep})
        repmap = {a: (b, t) for a, b, t in rep}
        for off in offs:
            if off < pos:
                raise RuntimeError(f'overlap at {self.rel}:{self.line(off)}')
            out.append(self.src[pos:off])
            pos = off
            if off in self.ins:
                closing, opening = self.ins[off]
                out.append(''.join(closing).encode())
                out.append(''.join(opening).encode())
            if off in repmap:
                b, t = repmap[off]
                out.append(t.encode())
                pos = b
        out.append(self.src[pos:])
        return b''.join(out)

def ext(c):
    return c.extent.start.offset, c.extent.end.offset

def strip_comments(s):
    s = re.sub(r'//[^\n]*', '', s)
    return re.sub(r'/\*.*?\*/', '', s, flags=re.S)

CURRENT = [None]
def rewritten(c):
    """a != b on strings is stored as !(a == b): the "!" isn't in the text."""
    if c.kind != K.UNARY_OPERATOR:
        return False
    a, b = ext(c)
    src = CURRENT[0].src
    return src[a:a+2] == b'!=' or (src[a:a+1] not in b'!-~*&+' and src[b-1:b] not in b'+-')

def core(c):
    """Through implicit casts and brackets to the expression itself."""
    while c.kind in (K.UNEXPOSED_EXPR, K.PAREN_EXPR):
        kids = [k for k in c.get_children()]
        if len(kids) != 1 or rewritten(kids[0]):
            return c
        # an implicit cast covers the same text; brackets one more each side
        c = kids[0]
    return c

class Visitor:
    def __init__(self, f):
        self.f = f

    def snippet(self, c):
        a, b = ext(c)
        return re.sub(r'\s+', ' ', self.f.t(a, b))

    # ---- statements ----
    def stmt(self, c):
        k = c.kind
        f = self.f
        a, b = ext(c)
        if k == K.COMPOUND_STMT:
            for ch in c.get_children():
                self.stmt(ch)
        elif k == K.DECL_STMT:
            for ch in c.get_children():
                if ch.kind == K.VAR_DECL:
                    self.var(ch)
        elif k == K.IF_STMT:
            self.if_stmt(c)
        elif k == K.FOR_STMT:
            self.for_stmt(c)
        elif k == K.WHILE_STMT:
            kids = list(c.get_children())
            cond, body = kids[0], kids[-1]
            if cond.kind != K.VAR_DECL:
                self.boolean(cond, False, True)
            self.stmt(body)
        elif k == K.DO_STMT:
            kids = list(c.get_children())
            self.stmt(kids[0])
            self.boolean(kids[-1], False, True)
        elif k == K.CXX_FOR_RANGE_STMT:
            kids = list(c.get_children())
            self.deletable(c)
            for ch in kids[:-1]:
                if ch.kind == K.VAR_DECL:
                    continue
                self.expr(ch)
            self.stmt(kids[-1])
        elif k == K.SWITCH_STMT:
            kids = list(c.get_children())
            self.expr(kids[0])
            self.stmt(kids[-1])
        elif k == K.CASE_STMT:
            kids = list(c.get_children())
            self.stmt(kids[-1])
        elif k == K.DEFAULT_STMT:
            self.stmt(list(c.get_children())[-1])
        elif k == K.RETURN_STMT:
            self.ret(c)
        elif k in (K.BREAK_STMT, K.CONTINUE_STMT):
            self.deletable(c)
        elif k == K.NULL_STMT:
            pass
        elif k.is_expression():
            self.deletable(c)
            self.expr(c, top=True)
        else:
            for ch in c.get_children():
                if ch.kind.is_statement():
                    self.stmt(ch)

    def semicolon(self, off):
        s = self.f.src
        i = off
        while True:
            while s[i:i+1] in (b' ', b'\t', b'\r', b'\n'):
                i += 1
            if s[i:i+2] == b'//':
                while s[i] != 10:
                    i += 1
                continue
            if s[i:i+2] == b'/*':
                i = s.index(b'*/', i) + 2
                continue
            break
        return i if s[i:i+1] == b';' else None

    def deletable(self, c):
        a, b = ext(c)
        if self.f.src[b-1:b] == b'}':
            end = b
        else:
            i = self.semicolon(b)
            if i is None:
                return
            end = i + 1
        mid = self.f.add('delete', a, b, self.snippet(c), '(nothing)')
        if mid < 0:
            return
        self.f.open(a, f'if (MLive({mid})) {{ ')
        self.f.close(end, ' }')

    def if_stmt(self, c):
        kids = list(c.get_children())
        a, b = ext(c)
        head = self.f.t(a, ext(kids[0])[0])
        if 'constexpr' in head:
            return
        i = 0
        if kids[0].kind in (K.DECL_STMT,):
            for ch in kids[0].get_children():
                if ch.kind == K.VAR_DECL:
                    self.var(ch)
            i = 1
        cond = kids[i]
        if cond.kind == K.VAR_DECL:
            self.var(cond)
            i += 1     # a condition that declares something is left alone
            if i < len(kids) and kids[i].kind.is_expression():
                i += 1
        else:
            self.boolean(cond, True, True)
            i += 1
        for ch in kids[i:]:
            self.stmt(ch)

    def for_stmt(self, c):
        a, b = ext(c)
        s = self.f.src
        i = s.index(b'(', a)
        depth, semis = 0, []
        j = i
        while True:
            ch = s[j:j+1]
            if ch in b'([{':
                depth += 1
            elif ch in b')]}':
                depth -= 1
                if depth == 0:
                    break
            elif ch == b';' and depth == 1:
                semis.append(j)
            j += 1
        close = j
        for ch in c.get_children():
            p = ext(ch)[0]
            if p > close:
                self.stmt(ch)
            elif p < semis[0]:
                if ch.kind == K.DECL_STMT:
                    for v in ch.get_children():
                        if v.kind == K.VAR_DECL:
                            self.var(v)
            elif p < semis[1]:
                self.boolean(ch, False, True)
            # the step (++Index) is left alone: breaking it only loops for ever

    def ret(self, c):
        kids = list(c.get_children())
        a, b = ext(c)
        if not kids:
            self.deletable(c)
            return
        e = kids[0]
        ce = core(e)
        t = canon(self.rettype) if self.rettype is not None else None
        if t is not None and t.kind == TK.BOOL or (t is None and canon(e.type).kind == TK.BOOL):
            self.boolean(e, True, True)
            return
        literal = ce.kind in (K.INTEGER_LITERAL, K.FLOATING_LITERAL, K.CXX_BOOL_LITERAL_EXPR, K.CXX_NULL_PTR_LITERAL_EXPR, K.INIT_LIST_EXPR)
        enumref = ce.kind == K.DECL_REF_EXPR and ce.referenced is not None and ce.referenced.kind == K.ENUM_CONSTANT_DECL
        if t is not None and t.kind not in (TK.LVALUEREFERENCE, TK.RVALUEREFERENCE, TK.VOID) and not literal and not enumref:
            i = self.semicolon(b)
            if i is not None:
                mid = self.f.add('return-nothing', a, b, self.snippet(c), 'return {}')
                if mid >= 0:
                    self.f.open(a, f'{{ if (MGone({mid})) {{ return {{}}; }} ')
                    self.f.close(i + 1, ' }')
        self.expr(e)

    def var(self, v):
        """A variable's starting value."""
        a, b = ext(v)
        toks = self.f.t(a, b)
        decl_start = self.f.src.rfind(b'\n', 0, a) + 1
        if 'constexpr' in self.f.t(decl_start, v.location.offset):
            return
        name_end = v.location.offset + len(v.spelling)
        kids = [k for k in v.get_children() if k.kind.is_expression() and ext(k)[0] >= name_end]
        # leave the size of an array alone
        text_after = strip_comments(self.f.t(name_end, b)).lstrip()
        if text_after.startswith('['):
            eq = self.f.src.find(b'=', name_end, b)
            if eq < 0:
                return
            kids = [k for k in kids if ext(k)[0] > eq]
        for k in kids:
            if canon(v.type).kind == TK.BOOL:
                self.boolean(k, True, True)
            else:
                self.expr(k)

    # ---- expressions ----
    def boolean(self, c, want_true, want_false):
        """An expression whose value is only ever read as yes or no."""
        e = core(c)
        f = self.f
        a, b = ext(e)
        if e.kind == K.BINARY_OPERATOR:
            L, R = list(e.get_children())
            op = strip_comments(f.t(ext(L)[1], ext(R)[0])).strip()
            if op == '&&':
                self.boolean(L, True, want_false)
                self.boolean(R, True, False)
                return
            if op == '||':
                self.boolean(L, want_true, True)
                self.boolean(R, False, True)
                return
            if op in RELOPS:
                self.relational(e, L, R, op, want_true, want_false)
                return
        if e.kind == K.UNARY_OPERATOR:
            child = list(e.get_children())[0]
            if f.t(a, ext(child)[0]).strip() == '!':
                self.boolean(child, want_false, want_true)
                return
        if e.kind == K.CXX_BOOL_LITERAL_EXPR:
            v = f.t(a, b)
            mid = f.add('constant', a, b, v, 'false' if v == 'true' else 'true')
            if mid >= 0:
                f.open(a, f'MFLIP({mid}, ')
                f.close(b, ')')
            return
        s = self.snippet(e)
        it = f.add('condition', a, b, s, 'true') if want_true else -1
        ifl = f.add('condition', a, b, s, 'false') if want_false else -1
        if it >= 0 or ifl >= 0:
            f.open(a, f'MCOND({it}, {ifl}, static_cast<bool>(')
            f.close(b, '))')
        if any(rewritten(x) for x in e.get_children()) or rewritten(e):
            return
        self.expr(e)

    def relational(self, e, L, R, op, want_true, want_false):
        f = self.f
        a, b = ext(e)
        la, lb = ext(L)
        ra, rb = ext(R)
        s = self.snippet(e)
        ib = -1
        if op in BOUND and is_arith(L.type) and is_arith(R.type):
            ib = f.add('boundary', a, b, s, f'{self.snippet(L)} {BOUND[op]} {self.snippet(R)}')
        it = f.add('condition', a, b, s, 'true') if want_true else -1
        ifl = f.add('condition', a, b, s, 'false') if want_false else -1
        if ib >= 0 or it >= 0 or ifl >= 0:
            f.open(a, f'{RELOPS[op]}({ib}, {it}, {ifl}, (')
            f.replace(lb, ra, '), (')
            f.close(b, '))')
        self.expr(L)
        self.expr(R)

    def expr(self, c, top=False):
        f = self.f
        k = c.kind
        a, b = ext(c)
        if k in (K.UNEXPOSED_EXPR, K.PAREN_EXPR):
            kids = list(c.get_children())
            if any(rewritten(x) for x in kids):
                self.boolean(c, True, True)
                return
            for ch in kids:
                self.expr_cast(ch, c, top)
            return
        if k == K.BINARY_OPERATOR:
            L, R = list(c.get_children())
            op = strip_comments(f.t(ext(L)[1], ext(R)[0])).strip()
            if op in ('&&', '||') or op in RELOPS:
                self.boolean(c, True, True)
                return
            if op == '=':
                self.expr(L)
                if canon(L.type).kind == TK.BOOL:
                    self.boolean(R, True, True)
                else:
                    self.expr(R)
                return
            if op in AROPS and is_arith(L.type) and is_arith(R.type):
                s = self.snippet(c)
                ls, rs = self.snippet(L), self.snippet(R)
                ids = f.add('arithmetic', a, b, s, f'{ls} {SWAPNAME[op]} {rs}')
                idl = f.add('drop-term', a, b, s, ls)
                idr = f.add('drop-term', a, b, s, rs) if op in ('+', '*', '^', '|', '&') else -1
                if ids >= 0 or idl >= 0 or idr >= 0:
                    f.open(a, f'{AROPS[op]}({ids}, {idl}, {idr}, (')
                    f.replace(ext(L)[1], ext(R)[0], '), (')
                    f.close(b, '))')
            self.expr(L)
            self.expr(R)
            return
        if k == K.COMPOUND_ASSIGNMENT_OPERATOR:
            L, R = list(c.get_children())
            op = strip_comments(f.t(ext(L)[1], ext(R)[0])).strip()
            if op in ASSIGNOPS and is_arith(L.type) and is_arith(R.type):
                s = self.snippet(c)
                ids = f.add('arithmetic', a, b, s, f'{self.snippet(L)} {SWAPASSIGN[op]} {self.snippet(R)}')
                ida = f.add('assign', a, b, s, f'{self.snippet(L)} = {self.snippet(R)}')
                if ids >= 0 or ida >= 0:
                    f.open(a, f'{ASSIGNOPS[op]}({ids}, {ida}, (')
                    f.replace(ext(L)[1], ext(R)[0], '), (')
                    f.close(b, '))')
            self.expr(L)
            self.expr(R)
            return
        if k == K.UNARY_OPERATOR:
            child = list(c.get_children())[0]
            ca, cb = ext(child)
            op = f.t(a, ca).strip() or 'post' + f.t(cb, b).strip()
            if op == '!':
                self.boolean(c, True, True)
                return
            if op == '-':
                cc = core(child)
                if cc.kind in (K.INTEGER_LITERAL, K.FLOATING_LITERAL):
                    mid = f.add('constant', a, b, self.snippet(c), self.snippet(child))
                    if mid >= 0:
                        f.open(a, f'MNEG({mid}, ')
                        f.replace(a, ca, '')
                        f.close(b, ')')
                    return
                if is_arith(child.type):
                    mid = f.add('arithmetic', a, b, self.snippet(c), self.snippet(child))
                    if mid >= 0:
                        f.open(a, f'MNEG({mid}, (')
                        f.replace(a, ca, '')
                        f.close(b, '))')
                self.expr(child)
                return
            if op in ('++', '--', 'post++') and is_arith(child.type):
                name = {'++': 'MPREINC', '--': 'MPREDEC', 'post++': 'MPOSTINC'}[op]
                swap = {'++': '--', '--': '++', 'post++': ' (no step)'}[op]
                mid = f.add('arithmetic', a, b, self.snippet(c), swap + self.snippet(child))
                if mid >= 0:
                    f.open(a, f'{name}({mid}, (')
                    if op == 'post++':
                        f.replace(cb, b, '')
                    else:
                        f.replace(a, ca, '')
                    f.close(b, '))')
                self.expr(child)
                return
            self.expr(child)
            return
        if k == K.CONDITIONAL_OPERATOR:
            C, A, B = list(c.get_children())
            self.boolean(C, True, True)
            if canon(c.type).kind == TK.BOOL:
                self.boolean(A, True, True)
                self.boolean(B, True, True)
            else:
                self.expr(A)
                self.expr(B)
            return
        if k == K.INTEGER_LITERAL:
            self.integer(c, None)
            return
        if k == K.FLOATING_LITERAL:
            v = f.t(a, b)
            num = float(re.sub(r'[fFlL\']+$', '', v))
            iu = f.add('constant', a, b, v, '1' if num == 0 else f'{num * 2:g}')
            idn = f.add('constant', a, b, v, '-1' if num == 0 else ('0' if num == 1 else f'{num / 2:g}'))
            if iu >= 0 or idn >= 0:
                f.open(a, f'MCF({iu}, {idn}, ')
                f.close(b, ')')
            return
        if k == K.CXX_BOOL_LITERAL_EXPR:
            self.boolean(c, True, True)
            return
        if k == K.DECL_REF_EXPR or k == K.MEMBER_REF_EXPR:
            r = c.referenced
            if r is not None and r.kind == K.ENUM_CONSTANT_DECL:
                parent = r.semantic_parent
                names = [e.spelling for e in parent.get_children() if e.kind == K.ENUM_CONSTANT_DECL]
                if len(names) > 1:
                    i = names.index(r.spelling)
                    alt = names[(i + 1) % len(names)]
                    if alt in ('Count',) and len(names) > 2:
                        alt = names[(i + 2) % len(names)]
                    text = f.t(a, b)
                    prefix = text[:text.rfind('::') + 2] if '::' in text else ''
                    mid = f.add('constant', a, b, text, prefix + alt)
                    if mid >= 0:
                        f.open(a, f'MPICK({mid}, ')
                        f.close(b, f', {prefix}{alt})')
                return
            if r is not None and r.kind == K.VAR_DECL and r.type.is_const_qualified() and is_arith(r.type) and k == K.DECL_REF_EXPR:
                # a named compile-time constant
                p = r.semantic_parent
                ra, _ = ext(r)
                try:
                    data = open(r.location.file.name, 'rb').read()
                    ls = data.rfind(b'\n', 0, r.location.offset) + 1
                    if b'constexpr' in data[ls:r.location.offset]:
                        if is_float(r.type):
                            iu = f.add('constant', a, b, f.t(a, b), f'{f.t(a, b)} x2')
                            idn = f.add('constant', a, b, f.t(a, b), f'{f.t(a, b)} /2')
                            fn = 'MCF'
                        else:
                            iu = f.add('constant', a, b, f.t(a, b), f'{f.t(a, b)} + 1')
                            idn = f.add('constant', a, b, f.t(a, b), f'{f.t(a, b)} - 1')
                            fn = 'MCI'
                        if iu >= 0 or idn >= 0:
                            f.open(a, f'{fn}({iu}, {idn}, ')
                            f.close(b, ')')
                except OSError:
                    pass
                return
            for ch in c.get_children():
                if ch.kind.is_expression():
                    self.expr(ch)
            return
        if k == K.CALL_EXPR:
            self.call(c)
            return
        if k == K.LAMBDA_EXPR:
            self.lam(c)
            return
        if k == K.CXX_UNARY_EXPR:
            return      # sizeof
        if k in (K.CXX_STATIC_CAST_EXPR, K.CXX_FUNCTIONAL_CAST_EXPR, K.CSTYLE_CAST_EXPR, K.CXX_REINTERPRET_CAST_EXPR, K.CXX_CONST_CAST_EXPR):
            for ch in c.get_children():
                if ch.kind.is_expression():
                    self.expr(ch)
            return
        for ch in c.get_children():
            if ch.kind.is_expression():
                self.expr(ch)

    def expr_cast(self, ch, parent, top):
        """A child under an implicit cast: whole numbers turned into another type keep a constant's type."""
        if ch.kind == K.INTEGER_LITERAL and parent.kind == K.UNEXPOSED_EXPR and is_arith(parent.type):
            self.integer(ch, parent.type)
            return
        self.expr(ch, top)

    def integer(self, c, as_type):
        f = self.f
        a, b = ext(c)
        v = f.t(a, b)
        clean = re.sub(r"[uUlL']+$", '', v.replace("'", ''))
        try:
            num = int(clean, 0)
        except ValueError:
            return
        big = num > 0xFFFF
        iu = f.add('constant', a, b, v, str(num + 1) if not big else v + ' + 1')
        idn = f.add('constant', a, b, v, str(num - 1) if not big else v + ' - 1') if num >= 1 and not big else -1
        if iu < 0 and idn < 0:
            return
        if as_type is not None and canon(as_type).kind != canon(c.type).kind:
            f.open(a, f'static_cast<{canon(as_type).spelling.replace("const ", "")}>(MCI({iu}, {idn}, ')
            f.close(b, '))')
        else:
            f.open(a, f'MCI({iu}, {idn}, ')
            f.close(b, ')')

    def call(self, c):
        f = self.f
        a, b = ext(c)
        kids = list(c.get_children())
        name = c.spelling
        args = list(c.get_arguments())
        guard = None
        if name in GUARDS1 and len(args) >= 1:
            guard = 1
        elif name in GUARDS2 and len(args) == 2:
            guard = 2
        if guard and is_arith(args[0].type) and f.src[a:a+1] not in b'"':
            aa = ext(args[0])[0]
            par = f.src.rfind(b'(', a, aa)
            if par > 0 and strip_comments(f.t(par + 1, aa)).strip() == '':
                s = self.snippet(c)
                first = self.snippet(args[0])
                i1 = f.add('drop-guard', a, b, s, first)
                i2 = f.add('drop-guard', a, b, s, self.snippet(args[1])) if guard == 2 else -1
                if i1 >= 0 or i2 >= 0:
                    f.open(a, f'MGUARD({i1}, {i2}, [&](auto&&... MA) {{ return ')
                    f.replace(par, par + 1, '(MA...); }, ')
                for x in args:
                    self.expr(x)
                return
        if name.startswith('operator') and len(kids) >= 1:
            for ch in kids:
                if ch.kind.is_expression():
                    self.expr(ch)
            return
        argext = {ext(x) for x in args}
        for ch in kids:
            if ch.kind.is_expression():
                if ext(ch) in argext:
                    continue
                self.expr(ch)
        for x in args:
            if ext(x)[1] > ext(x)[0] and ext(x)[0] >= a and ext(x)[1] <= b:
                self.expr(x)

    def lam(self, c):
        old = getattr(self, 'rettype', None)
        for ch in c.get_children():
            if ch.kind == K.COMPOUND_STMT:
                self.rettype = None
                self.stmt(ch)
        self.rettype = old

    # ---- declarations ----
    def walk(self, c, path):
        for ch in c.get_children():
            if ch.location.file is None or ch.location.file.name != path:
                # namespaces reopen in the file; others belong to included files
                continue
            k = ch.kind
            if k == K.NAMESPACE or k == K.UNEXPOSED_DECL or k == K.LINKAGE_SPEC:
                self.walk(ch, path)
            elif k in (K.STRUCT_DECL, K.CLASS_DECL):
                if ch.is_definition():
                    old = self.f.func
                    self.f.func = ch.spelling
                    self.walk(ch, path)
                    self.f.func = old
            elif k == K.FIELD_DECL:
                old = self.f.func
                self.f.func = f'{old}::{ch.spelling} (default)'
                self.var(ch)
                self.f.func = old
            elif k in (K.FUNCTION_DECL, K.CXX_METHOD, K.FUNCTION_TEMPLATE, K.CONSTRUCTOR, K.DESTRUCTOR, K.CONVERSION_FUNCTION):
                if not ch.is_definition():
                    continue
                a, b = ext(ch)
                body = [x for x in ch.get_children() if x.kind == K.COMPOUND_STMT]
                if not body:
                    continue
                head = self.f.t(self.f.src.rfind(b'\n', 0, a) + 1, ext(body[0])[0])
                if 'constexpr' in head:
                    continue
                old = self.f.func
                self.f.func = (old + '::' if old != '?' else '') + ch.spelling.split('<')[0]
                self.rettype = ch.result_type
                self.stmt(body[0])
                self.f.func = old

index = ci.Index.create()
for rel in FILES:
    path = f'{SIM}/{rel}'
    tu = index.parse(path, args=ARGS)
    bad = [d for d in tu.diagnostics if d.severity >= 3]
    for d in bad[:5]:
        print('parse:', d, file=sys.stderr)
    f = File(path, rel)
    CURRENT[0] = f
    v = Visitor(f)
    v.rettype = None
    before = len(mutants)
    v.walk(tu.cursor, path)
    out = f'{OUT}/{rel}'
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'wb').write(f.render())
    print(f'{rel}: {len(mutants) - before} mutants')
json.dump(mutants, open(f'{OUT}/mutants.json', 'w'), indent=0)
print('total', len(mutants))
