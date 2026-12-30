"""Tira do mapa completo (OpenStreetMap) o que o Overture não traz: faixas, número de faixas, rotatórias,
pedágio, radares e lombadas. Entrada: PBF já filtrado. Saída: vetores simples em extras/."""
import osmium, sys, os, re, numpy as np
ent, sai = sys.argv[1], sys.argv[2]
os.makedirs(sai, exist_ok=True)
textos = {'': 0}; lista = ['']
def tx(s):
    s = (s or '').strip()
    i = textos.get(s)
    if i is None: i = textos[s] = len(lista); lista.append(s)
    return i
def num(s):
    m = re.match(r'\s*(\d+)', s or ''); return min(255, int(m.group(1))) if m else 0
V = []; N = []; no = {}
class Rel(osmium.SimpleHandler):
    def __init__(s): super().__init__(); s.dev = {}
    def relation(s, r):
        if r.tags.get('type') != 'enforcement': return
        t = r.tags.get('enforcement', ''); mx = num(r.tags.get('maxspeed'))
        dev = [m.ref for m in r.members if m.type == 'n' and m.role == 'device']; de = [m.ref for m in r.members if m.type == 'n' and m.role == 'from']
        for d in dev: s.dev.setdefault(d, []).append((t, mx, de[0] if de else 0))
R = Rel(); R.apply_file(ent)
quer = {x[2] for l in R.dev.values() for x in l if x[2]}
class H(osmium.SimpleHandler):
    def node(s, n):
        t = n.tags; k = 0; mx = num(t.get('maxspeed')); d = -1
        if n.id in quer or n.id in R.dev: no[n.id] = (n.location.x, n.location.y)
        if t.get('highway') == 'speed_camera': k = 10
        elif t.get('traffic_calming') in ('bump', 'hump', 'table', 'cushion', 'yes', 'mini_bumps', 'rumble_strip', 'dynamic_bump'): k = 30 if t.get('traffic_calming') != 'rumble_strip' else 31
        elif t.get('highway') == 'traffic_signals': k = 1
        elif t.get('barrier') == 'toll_booth': k = 2
        elif n.id in R.dev: k = 12 if any(x[0] == 'traffic_signals' for x in R.dev[n.id]) else 10
        if not k: return
        try: d = int(float(t.get('direction', '-1'))) % 360 if t.get('direction') else -1
        except ValueError: d = -1
        for x in R.dev.get(n.id, []):
            if x[1] and not mx: mx = x[1]
        N.append((n.location.x, n.location.y, k, mx, d, n.id))
    def way(s, w):
        t = w.tags
        if 'highway' not in t: return
        L, F, B = num(t.get('lanes')), num(t.get('lanes:forward')), num(t.get('lanes:backward'))
        a, f, b = t.get('turn:lanes', ''), t.get('turn:lanes:forward', ''), t.get('turn:lanes:backward', '')
        j = {'roundabout': 1, 'circular': 1, 'mini_roundabout': 1}.get(t.get('junction', ''), 0); p = 1 if t.get('toll') == 'yes' else 0
        if not (L or F or B or a or f or b or j or p): return
        try: p0, p1 = w.nodes[0].location, w.nodes[-1].location
        except Exception: return
        if not p0.valid() or not p1.valid(): return
        V.append((w.id, p0.x, p0.y, p1.x, p1.y, L, F, B, j, p, tx(a), tx(f), tx(b)))
h = H(); h.apply_file(ent, locations=True, idx='flex_mem')
V = np.array(V, np.int64).reshape(-1, 13); V = V[np.argsort(V[:, 0], kind='stable')]
for i, (n, t) in enumerate((('id', np.uint64), ('x0', np.int32), ('y0', np.int32), ('x1', np.int32), ('y1', np.int32), ('l', np.uint8), ('lf', np.uint8), ('lb', np.uint8), ('j', np.uint8), ('p', np.uint8), ('t', np.uint32), ('tf', np.uint32), ('tb', np.uint32))):
    V[:, i].astype(t).tofile(f'{sai}/via_{n}.bin')
fr = []
for x in N:
    d = x[4]
    for y in R.dev.get(x[5], []):
        if d < 0 and y[2] in no:
            a = no[y[2]]; dx = (x[0] - a[0]) * np.cos(np.radians(x[1] / 1e7)); dy = x[1] - a[1]
            if dx or dy: d = int(round(np.degrees(np.arctan2(dx, dy)))) % 360
    fr.append((x[0], x[1], x[2], x[3], d))
P = np.array(fr, np.int64).reshape(-1, 5)
for i, (n, t) in enumerate((('x', np.int32), ('y', np.int32), ('t', np.uint8), ('mx', np.uint8), ('d', np.int16))): P[:, i].astype(t).tofile(f'{sai}/pt_{n}.bin')
b = [s.encode() for s in lista]; o = np.zeros(len(b) + 1, np.uint32); o[1:] = np.cumsum([len(s) for s in b]); o.tofile(f'{sai}/txt_off.bin'); open(f'{sai}/txt.bin', 'wb').write(b''.join(b))
import collections
print('vias', len(V), 'com faixas de conversao', int(((V[:, 10] > 0) | (V[:, 11] > 0) | (V[:, 12] > 0)).sum()), 'com numero de faixas', int((V[:, 5] > 0).sum()), 'rotatorias', int(V[:, 8].sum()), 'pedagio', int(V[:, 9].sum()))
print('pontos', dict(collections.Counter(P[:, 2].tolist())), 'textos', len(lista))
