import json, numpy as np, pyarrow.parquet as pq, pyarrow as pa, pyarrow.compute as pc, shapely, collections, time
from cats import OV
# nomes dos municípios
FIX={1502954:'Eldorado do Carajás',1506500:'Santa Izabel do Pará',2306306:'Itapajé',2401305:'Campo Grande',2405306:'Januário Cicco',2410306:'Serra Caiada',2513653:'Joca Claudino',2515401:'São Vicente do Seridó',2601607:'Belém do São Francisco',2606903:'Iguaracy',2608503:'Lagoa de Itaenga',2613107:'São Caetano',3108909:'Brazópolis',3303807:'Paraty',3305901:'Trajano de Moraes',3515004:'Embu das Artes',3530805:'Mogi Mirim',3550001:'São Luiz do Paraitinga',4317103:"Sant'Ana do Livramento",5107008:'Poxoréu'}
m=json.load(open('mun.json')); 
for r in m:
    if r[0] in FIX: r[2]=FIX[r[0]]
json.dump(m,open('mun.json','w'),ensure_ascii=False)
open('lug/mun.tsv','w').write(''.join(f"{c}\t{uf}\t{n}\t{la}\t{lo}\t{cap}\n" for c,uf,n,la,lo,cap in m))
P=shapely.from_wkb(open('brasil_land.wkb','rb').read()).buffer(0.01); shapely.prepare(P)
f=pq.ParquetFile('lugares.parquet'); X=[];Y=[];C=[];K=[]; nomes=open('lug/pl_txt.bin','wb'); off=[0]; tot=0; t0=time.time(); cc=collections.Counter()
for b in f.iter_batches(200000,columns=['names','basic_category','confidence','operating_status','bbox']):
    b=pa.Table.from_batches([b]); n=pc.struct_field(b['names'].combine_chunks(),'primary'); bb=b['bbox'].combine_chunks()
    x=pc.struct_field(bb,'xmin').to_numpy(zero_copy_only=False); y=pc.struct_field(bb,'ymin').to_numpy(zero_copy_only=False)
    cf=pc.fill_null(b['confidence'],0.5).to_numpy(); ok=(cf>=0.3)&(~pc.fill_null(pc.equal(b['operating_status'],'permanently_closed'),False).to_numpy())&pc.is_valid(n).to_numpy(zero_copy_only=False)
    ok&=shapely.contains_xy(P,x,y); idx=np.where(ok)[0]; n=n.take(pa.array(idx)).to_pylist(); cat=b['basic_category'].take(pa.array(idx)).to_pylist()
    for s,c in zip(n,cat):
        s=' '.join(s.split())[:80].encode(); nomes.write(s); tot+=len(s); off.append(tot); k=OV.get(c or '',0); C.append(k)
        if not k: cc[c]+=1
    X.append(np.rint(x[idx]*1e5).astype(np.int32)); Y.append(np.rint(y[idx]*1e5).astype(np.int32)); K.append((cf[idx]*100).astype(np.uint8))
nomes.close(); np.concatenate(X).tofile('lug/pl_x.bin'); np.concatenate(Y).tofile('lug/pl_y.bin'); np.array(C,np.uint8).tofile('lug/pl_c.bin'); np.concatenate(K).tofile('lug/pl_k.bin'); np.array(off,np.uint64).tofile('lug/pl_off.bin')
print('lugares',len(C),'sem categoria',cc.most_common(25),round(time.time()-t0))
