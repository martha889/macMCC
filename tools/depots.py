"""depots.py <download folder> <game folder> <out>: writes the Steam depots whose files are ALL in the game folder at the
size Steam's own manifest gives. The files came straight from Steam's servers, not through the Steam app, so Steam cannot list them."""
import os, re, struct, sys
def var(b, i):
    r = s = 0
    while True:
        c = b[i]; i += 1; r |= (c & 127) << s; s += 7
        if c < 128: return r, i
def fields(b):
    i = 0
    while i < len(b):
        k, i = var(b, i); w = k & 7
        if w == 0: v, i = var(b, i)
        elif w == 2: n, i = var(b, i); v = b[i:i+n]; i += n
        elif w == 1: v = b[i:i+8]; i += 8
        elif w == 5: v = b[i:i+4]; i += 4
        else: raise ValueError('bad manifest')
        yield k >> 3, v
src, game, out = sys.argv[1:4]; D = os.path.join(src, '.DepotDownloader')
have = {}
for r, _, fs in os.walk(game):
    for f in fs: p = os.path.join(r, f); have[os.path.relpath(p, game).lower()] = os.path.getsize(p)
ok = []
for m in sorted(os.listdir(D)):
    g = re.fullmatch(r'(\d+)_\d+\.manifest', m)
    if not g: continue
    b = open(os.path.join(D, m), 'rb').read(); magic, n = struct.unpack_from('<II', b)
    if magic != 0x71F617D0: raise SystemExit(m + ': not a Steam manifest')
    total = miss = 0; first = ''
    for k, v in fields(b[8:8+n]):
        if k != 1: continue
        e = dict(fields(v)); name = e[1].decode().replace('\\', '/')
        if e.get(3, 0) & 64: continue
        total += 1
        if have.get(name.lower()) != e.get(2, 0): miss += 1; first = first or name
    if total and not miss: ok.append(g[1])
    print(g[1], f'{total} files, {miss} not here' + (f' (e.g. {first})' if miss else ': complete'))
open(out, 'w').write('\n'.join(ok) + '\n'); print('complete:', ' '.join(ok))
