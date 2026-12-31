import pyarrow.parquet as pq, numpy as np, shapely, shutil, os, collections, re
P=shapely.from_wkb(open('brasil_buf.wkb','rb').read()); shapely.prepare(P)
T={'traffic_signals':1,'toll_booth':2,'motorway_junction':3,'gate':4,'lift_gate':4}
t=pq.read_table('infra.parquet',columns=['class','source_tags','geometry','names']).to_pylist()
for a in ('txt.bin','txt_off.bin'):
    if not os.path.exists('flat/orig_'+a): shutil.copy('flat/'+a,'flat/orig_'+a)
off=np.fromfile('flat/orig_txt_off.bin',np.uint32); dat=open('flat/orig_txt.bin','rb').read(); n0=len(off)-1
novos=[]; ix={}; X=[];Y=[];K=[];S=[]; C=collections.Counter(); ex=collections.Counter()
for r in t:
    k=T.get(r['class'])
    if not k: continue
    g=shapely.from_wkb(r['geometry'])
    if g.geom_type!='Point': 
        C[r['class']+' '+g.geom_type]+=1; continue
    if not P.contains(g): continue
    tg=dict(r['source_tags'] or []); s=0
    if k==3:
        ref=(tg.get('ref') or '').strip()
        if not ref: continue
        ref=re.sub(r'\s*;\s*','/',ref)
        if len(ref)>12: ex['longo '+ref]+=1; continue
        ex[re.sub(r'\d+','9',ref)]+=1
        if ref not in ix: ix[ref]=n0+len(novos); novos.append(ref)
        s=ix[ref]
    X.append(round(g.x*1e7)); Y.append(round(g.y*1e7)); K.append(k); S.append(s); C[k]+=1
print(C); print(ex.most_common(40))
np.array(X,np.int32).tofile('flat/pto_x.bin'); np.array(Y,np.int32).tofile('flat/pto_y.bin'); np.array(K,np.uint8).tofile('flat/pto_t.bin'); np.array(S,np.uint32).tofile('flat/pto_txt.bin')
b=[s.encode() for s in novos]; o=[int(off[-1])]
for s in b: o.append(o[-1]+len(s))
np.concatenate([off,np.array(o[1:],np.uint32)]).tofile('flat/txt_off.bin'); open('flat/txt.bin','wb').write(dat+b''.join(b))
