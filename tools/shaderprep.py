"""shaderprep.py <folder of .dxbc> <learn folder>: rewrites each Direct3D 11 shader to Metal, as the app's own helper does for a new one."""
import json, os, sys
from concurrent.futures import ProcessPoolExecutor
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'third_party', 'daisy', 'pe2mac'); sys.path.insert(0, R)
import dxbc
def put(p, t):   # whole or not at all: the game may be reading the folder
    with open(p + '.tmp', 'w') as f: f.write(t)
    os.replace(p + '.tmp', p)
def one(a):
    src, out = a; n = os.path.basename(src)[:-5]; b = open(src, 'rb').read()
    try: text, bind = dxbc.rewrite(b, n)
    except dxbc.Bad as e: return str(e)
    except Exception as e: return type(e).__name__
    put(f'{out}/{n}.metal', text); put(f'{out}/{n}.json', json.dumps(bind)); return ''
if __name__ == '__main__':
    src, out = sys.argv[1:3]; L = [(f'{src}/{f}', out) for f in os.listdir(src) if f.endswith('.dxbc')]; why = {}
    with ProcessPoolExecutor(max(1, os.cpu_count() * 2 // 3)) as ex:
        for r in ex.map(one, L, chunksize=64): why[r] = why.get(r, 0) + 1
    print(why.pop('', 0), 'rewritten;', 'left for the game itself:' if why else 'none left', ', '.join(f'{n} {k}' for k, n in sorted(why.items(), key=lambda x: -x[1])[:6]))
