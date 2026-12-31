"""Baixa as ruas e as balsas do Overture (Brasil e 20 km de fronteira). Cada grupo vira um arquivo em ruas/."""
import concurrent.futures as cf, glob, os, sys, time
import pyarrow as pa, pyarrow.compute as pc, pyarrow.parquet as pq, shapely
from overture import arquivo, chaves, grupos

P = shapely.from_wkb(open("brasil_buf.wkb", "rb").read())
shapely.prepare(P)
COLS = ["id", "sources", "names", "subtype", "class", "subclass", "connectors", "road_flags", "access_restrictions", "speed_limits",
        "prohibited_transitions", "destinations", "routes", "road_surface", "geometry", "bbox"]
AGUA = ["id", "names", "subtype", "class", "connectors", "access_restrictions", "routes", "geometry", "bbox", "sources"]
os.makedirs("ruas", exist_ok=True)
os.makedirs("agua", exist_ok=True)
t0 = time.time()


def insiste(f, *a):
    for t in range(7):
        try:
            return f(*a)
        except Exception as e:
            print("de novo", a[0], str(e)[:120], flush=True)
            time.sleep(4 * (t + 1))
    raise SystemExit("não consegui baixar %s" % (a,))


def ver(k):
    pf = arquivo(k, 1 << 20)
    falta = [c for c in COLS if c not in pf.schema_arrow.names]
    if falta:
        raise SystemExit("o Overture mudou: as ruas não têm mais %s" % falta)
    return [(k, g) for g, x0, y0, x1, y1 in grupos(pf) if P.intersects(shapely.box(x0, y0, x1, y1))]


def pega(t):
    i, k, gs = t
    pf, n, b = arquivo(k), 0, 0
    for g in gs:
        s = "%d_%04d.parquet" % (i, g)
        tb = pf.read_row_group(g, columns=COLS, use_threads=False)
        ag = tb.filter(pc.equal(tb["subtype"], "water")).select(AGUA)
        if ag.num_rows:
            pq.write_table(ag, "agua/" + s, compression="zstd")
            b += ag.num_rows
        tb = tb.filter(pc.equal(tb["subtype"], "road"))
        c = tb["bbox"].combine_chunks()
        v = lambda n: c.field(n).to_numpy(zero_copy_only=False)
        tb = tb.filter(pa.array(shapely.contains_xy(P, (v("xmin") + v("xmax")) / 2, (v("ymin") + v("ymax")) / 2)))
        pq.write_table(tb, "ruas/" + s, compression="zstd")
        n += tb.num_rows
    return n, b


ks = chaves("theme=transportation/type=segment/")
with cf.ThreadPoolExecutor(8) as ex:
    achou = [r for r in ex.map(lambda k: insiste(ver, k), ks) if r]
print("arquivos", len(ks), "com Brasil", len(achou), "grupos", sum(map(len, achou)), round(time.time() - t0), "s", flush=True)
lotes = []
for i, r in enumerate(achou):                       # 12 grupos seguidos por vez, para cada pedido ficar pequeno
    for j in range(0, len(r), 12):
        lotes.append((i, r[0][0], [g for _, g in r[j:j + 12]]))
n = b = 0
with cf.ThreadPoolExecutor(4) as ex:
    for q, (x, y) in enumerate(ex.map(lambda l: insiste(pega, l), lotes)):
        n += x
        b += y
        if q % 10 == 0:
            print(q, "/", len(lotes), n, round(time.time() - t0), "s", flush=True)
pq.write_table(pa.concat_tables([pq.read_table(f) for f in sorted(glob.glob("agua/*.parquet"))]), "agua.parquet")
print("ruas", n, "agua", b, round(time.time() - t0), "s")
if n < 11_000_000 or b < 500:
    raise SystemExit("vieram poucas ruas: %d, e %d trechos de água" % (n, b))
