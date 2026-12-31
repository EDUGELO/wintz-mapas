"""Onde ficam os dados do Overture Maps e como baixar só a parte do Brasil."""
import os, re, sys, time
import fsspec, pyarrow as pa, pyarrow.compute as pc, pyarrow.parquet as pq, requests

BASE = "https://overturemaps-us-west-2.s3.amazonaws.com/"
BB = (-74.2, -34.0, -28.5, 5.5)


def lista(**p):
    for t in range(6):
        try:
            r = requests.get(BASE, params={"list-type": "2", **p}, timeout=60)
            r.raise_for_status()
            return r.text
        except Exception as e:
            erro = e
            time.sleep(5 * (t + 1))
    raise SystemExit("não consegui listar o Overture: %s" % erro)


def versao():
    """a publicação mais nova (sai uma por mês); fica em versao.txt para todas as etapas usarem a mesma"""
    if os.path.exists("versao.txt"):
        return open("versao.txt").read().strip()
    v = sorted(re.findall(r"<Prefix>release/(\d{4}-\d\d-\d\d\.\d+)/</Prefix>", lista(prefix="release/", delimiter="/")))
    if not v:
        raise SystemExit("não achei as publicações do Overture")
    open("versao.txt", "w").write(v[-1])
    return v[-1]


def chaves(tipo):
    ks, tok = [], None
    while True:
        p = {"prefix": "release/%s/%s" % (versao(), tipo)}
        if tok:
            p["continuation-token"] = tok
        t = lista(**p)
        ks += re.findall(r"<Key>([^<]+\.parquet)</Key>", t)
        m = re.search(r"<NextContinuationToken>([^<]+)", t)
        if not m:
            break
        tok = m.group(1)
    if not ks:
        raise SystemExit("sem arquivos em " + tipo)
    return ks


def arquivo(k, bloco=4 << 20):
    return pq.ParquetFile(fsspec.filesystem("http").open(BASE + k, block_size=bloco, cache_type="readahead"))


def grupos(pf):
    """grupos de linhas do arquivo que encostam na caixa do Brasil: (número, x0, y0, x1, y1)"""
    md, r = pf.metadata, []
    ci = {md.row_group(0).column(i).path_in_schema: i for i in range(md.row_group(0).num_columns)}
    for g in range(md.num_row_groups):
        c = lambda n: md.row_group(g).column(ci["bbox." + n]).statistics
        x0, x1, y0, y1 = c("xmin").min, c("xmin").max, c("ymin").min, c("ymin").max
        if x1 < BB[0] or x0 > BB[2] or y1 < BB[1] or y0 > BB[3]:
            continue
        r.append((g, x0, y0, x1, y1))
    return r


def baixar(tipo, cols, saida, filtro=None, minimo=1):
    w, tot = None, 0
    for k in chaves(tipo):
        for t in range(6):                      # recomeça o arquivo inteiro se a conexão cair
            try:
                pf = arquivo(k)
                falta = [c for c in cols if c not in pf.schema_arrow.names]
                if falta:
                    raise SystemExit("o Overture mudou: %s não tem mais %s" % (tipo, falta))
                tabs = []
                for g, *_ in grupos(pf):
                    tb = pf.read_row_group(g, columns=cols)
                    x, y = pc.struct_field(tb["bbox"], "xmin"), pc.struct_field(tb["bbox"], "ymin")
                    tb = tb.filter(pc.and_(pc.and_(pc.greater_equal(x, BB[0]), pc.less_equal(x, BB[2])), pc.and_(pc.greater_equal(y, BB[1]), pc.less_equal(y, BB[3]))))
                    if filtro:
                        tb = filtro(tb)
                    if tb.num_rows:
                        tabs.append(tb)
                break
            except (SystemExit, KeyboardInterrupt):
                raise
            except Exception as e:
                print("de novo", k[-30:], str(e)[:120], flush=True)
                time.sleep(5 * (t + 1))
        else:
            raise SystemExit("não consegui baixar " + k)
        for tb in tabs:
            if w is None:
                w = pq.ParquetWriter(saida, tb.schema, compression="zstd")
            w.write_table(tb.cast(w.schema))
            tot += tb.num_rows
    if w:
        w.close()
    print(saida, tot, flush=True)
    if tot < minimo:
        raise SystemExit("%s veio com só %d linhas" % (saida, tot))


if __name__ == "__main__":
    q = sys.argv[1]
    if q == "versao":
        print(versao())
    elif q == "lugares":
        baixar("theme=places/type=place/", ["names", "basic_category", "confidence", "operating_status", "bbox"], "lugares.parquet", minimo=5_000_000)
    elif q == "pontos":
        cl = pa.array(["traffic_signals", "toll_booth", "motorway_junction", "gate", "lift_gate"])
        baixar("theme=base/type=infrastructure/", ["class", "source_tags", "geometry", "names", "bbox"], "infra.parquet", lambda t: t.filter(pc.is_in(t["class"], cl)), minimo=100_000)
