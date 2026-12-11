"""Check instance files against the Input section of the statement.

usage: uv run tools/check_input.py FILE...
prints `ok FILE` or `FAIL FILE: reason` for each file; exit code 1 if any file fails.
It does not check that a valid order exists.
"""
import re
import sys
from collections import deque

INTEGER = re.compile(r'[0-9]+')
REAL = re.compile(r'[0-9]{1,3}(\.[0-9]{1,3})?')


class Bad(Exception):
    pass


class Tokens:
    def __init__(self, text):
        self.items = text.split()
        self.next = 0

    def take(self):
        if self.next >= len(self.items):
            raise Bad('too few tokens')
        self.next += 1
        return self.items[self.next - 1]

    def integer(self, lo, hi, what):
        token = self.take()
        if not INTEGER.fullmatch(token) or not lo <= int(token) <= hi:
            raise Bad(f'{what} = {token!r} is not an integer in [{lo}, {hi}]')
        return int(token)

    def real(self, hi, what):
        token = self.take()
        if not REAL.fullmatch(token) or not float(token) <= hi:
            raise Bad(f'{what} = {token!r} is not a real in [0, {hi}] in the exact format')
        return float(token)


def acyclic(n, edges):
    succ = [[] for _ in range(n + 1)]
    indegree = [0] * (n + 1)
    for u, v in edges:
        succ[u].append(v)
        indegree[v] += 1
    ready = deque(i for i in range(1, n + 1) if indegree[i] == 0)
    seen = 0
    while ready:
        u = ready.popleft()
        seen += 1
        for v in succ[u]:
            indegree[v] -= 1
            if indegree[v] == 0:
                ready.append(v)
    return seen == n


def check(text):
    t = Tokens(text)
    n = t.integer(1, 500, 'N')
    t.integer(1, 200000, 'L0')
    t.integer(1, 10**15, 'B')
    for i in range(1, n + 1):
        t.real(100, f'Q_{i}')
        t.integer(0, 50000, f'O_{i}')
        t.integer(1, 10000, f'pin_{i}')
        t.integer(1, 10000, f'pout_{i}')
    for name, hi in (('S', 100), ('R', 1)):
        for i in range(1, n + 1):
            for j in range(1, n + 1):
                if t.real(hi, f'{name}_{i},{j}') != 0 and i == j:
                    raise Bad(f'{name}_{i},{i} is not 0')
    m = t.integer(0, 5000, 'M')
    edges = [(t.integer(1, n, 'u'), t.integer(1, n, 'v')) for _ in range(m)]
    if any(u == v for u, v in edges):
        raise Bad('an edge has u = v')
    if len(set(edges)) != m:
        raise Bad('two edges are the same')
    if not acyclic(n, edges):
        raise Bad('the precedence graph has a cycle')
    for i in range(1, n + 1):
        lo = t.integer(1, n, f'l_{i}')
        hi = t.integer(1, n, f'r_{i}')
        if lo > hi:
            raise Bad(f'l_{i} > r_{i}')
    if t.next != len(t.items):
        raise Bad('extra tokens at the end')


def main():
    if sys.argv[1:2] in ([], ["--help"]):
        sys.exit(__doc__)
    failed = False
    for path in sys.argv[1:]:
        try:
            with open(path, encoding='ascii') as f:
                check(f.read())
            print(f'ok {path}')
        except (Bad, UnicodeDecodeError) as e:
            print(f'FAIL {path}: {e}')
            failed = True
    sys.exit(1 if failed else 0)


if __name__ == '__main__':
    main()
