"""Achata os arquivos do Overture em vetores simples para o montador em C++."""
import pyarrow.parquet as pq, pyarrow as pa, pyarrow.compute as pc, numpy as np, glob, os, sys, time, struct
SAI='flat/'
H=np.full(256,0,np.uint64)
for i,ch in enumerate(b'0123456789abcdef'): H[ch]=i
for i,ch in enumerate(b'ABCDEF'): H[ch]=10+i
POS=[i for i in range(36) if i not in (8,13,18,23)]
def comb(a): return a.combine_chunks() if isinstance(a,pa.ChunkedArray) else a
def h64(arr):
    """uuid em texto -> 64 bits (mistura as duas metades); nulo = 0"""
    arr=comb(arr); n=len(arr)
    if n==0: return np.zeros(0,np.uint64)
    if pa.types.is_dictionary(arr.type): arr=arr.dictionary_decode()
    arr=arr.cast(pa.large_string())
    nul=np.zeros(n,bool)
    if arr.null_count: nul=arr.is_null().to_numpy(zero_copy_only=False); arr=pc.fill_null(arr,'0'*36)
    ln=pc.binary_length(arr).to_numpy(zero_copy_only=False)
    out=np.zeros(n,np.uint64)
    if (ln==36).all():
        arr=pa.concat_arrays([arr]) if arr.offset else arr
        off=np.frombuffer(arr.buffers()[1],np.int64,n+1+arr.offset)[arr.offset:]
        d=np.frombuffer(arr.buffers()[2],np.uint8)[off[0]:off[0]+36*n].reshape(n,36)
        hi=np.zeros(n,np.uint64); lo=np.zeros(n,np.uint64)
        for j in POS[:16]: hi=(hi<<np.uint64(4))|H[d[:,j]]
        for j in POS[16:]: lo=(lo<<np.uint64(4))|H[d[:,j]]
        out=hi^(lo*np.uint64(0x9E3779B97F4A7C15))
    else: raise SystemExit('id estranho')
    out[nul]=0
    return out
CLS=['motorway','trunk','primary','secondary','tertiary','residential','living_street','unclassified','service','track','unknown']
SUB=['link','driveway','parking_aisle','alley']
FL=['is_bridge','is_link','is_tunnel','is_under_construction','is_abandoned','is_covered','is_indoor']
SURF=['unknown','paved','unpaved','gravel','dirt','paving_stones','metal']
files={}
def w(nome,a,tp):
    f=files.get(nome)
    if f is None: f=files[nome]=open(SAI+nome+'.bin','wb')
    np.asarray(a).astype(tp).tofile(f)
nomes={'':0}; lista=['']
def ids_texto(arr):
    """texto -> número global"""
    arr=comb(arr)
    if len(arr)==0: return np.zeros(0,np.uint32)
    if pa.types.is_dictionary(arr.type): arr=arr.dictionary_decode()
    d=pc.fill_null(arr,'').dictionary_encode()
    m=np.zeros(max(1,len(d.dictionary)),np.uint32)
    for i,s in enumerate(d.dictionary.to_pylist()):
        s=' '.join((s or '').split()); g=nomes.get(s)
        if g is None: g=nomes[s]=len(lista); lista.append(s)
        m[i]=g
    return m[d.indices.to_numpy(zero_copy_only=False)]
def fld(st,n):
    """campo de struct respeitando nulos do pai"""
    return pc.struct_field(st,n)
def betw(st,n):
    b=comb(fld(st,'between')); b=pc.fill_null(pc.list_element(pc.if_else(pc.is_valid(b),b,pa.scalar([0.0,1.0],type=b.type)),0),0.0),pc.fill_null(pc.list_element(pc.if_else(pc.is_valid(b),b,pa.scalar([0.0,1.0],type=b.type)),1),1.0)
    return comb(b[0]).to_numpy(zero_copy_only=False),comb(b[1]).to_numpy(zero_copy_only=False)
def cod(arr,tab,padrao=255):
    r=pc.fill_null(pc.index_in(comb(arr).cast(pa.string()),pa.array(tab)),padrao)
    return comb(r).to_numpy(zero_copy_only=False)
def abre(col):
    col=comb(col); par=comb(pc.list_parent_indices(col)).to_numpy(zero_copy_only=False); ch=comb(pc.list_flatten(col)); return par,ch
rid=0; t0=time.time()
arqs=sorted(glob.glob('ruas/*.parquet'))
CARRO=pa.array(['motor_vehicle','car','vehicle'])
for fi,a in enumerate(arqs):
    t=pq.read_table(a)
    m=pc.is_in(t['class'],pa.array(CLS))
    t=t.filter(m); n=t.num_rows
    if n==0: continue
    base=rid; rid+=n
    w('seg_id',h64(t['id']),np.uint64)
    w('seg_cls',cod(t['class'],CLS),np.uint8); w('seg_sub',cod(t['subclass'],SUB),np.uint8)
    # geometria (WKB LineString little endian)
    g=comb(t['geometry'])
    if pa.types.is_extension(g.type) if hasattr(pa.types,'is_extension') else isinstance(g.type,pa.ExtensionType): g=g.storage
    g=g.cast(pa.large_binary()); g=pa.concat_arrays([g]) if g.offset else g
    off=np.frombuffer(g.buffers()[1],np.int64,n+1); dat=np.frombuffer(g.buffers()[2],np.uint8)
    ln=np.diff(off); npt=(ln-9)//16
    assert ((ln-9)%16==0).all() and (dat[off[:-1]]==1).all() and (dat[off[:-1]+1]==2).all(), a
    # máscara dos cabeçalhos
    keep=np.ones(int(off[-1]-off[0]),bool); st=off[:-1]-off[0]
    for j in range(9): keep[st+j]=False
    xy=np.frombuffer(dat[off[0]:off[-1]][keep].tobytes(),'<f8').reshape(-1,2)
    w('pt',np.rint(xy*1e7),np.int32)       # lon,lat *1e7
    w('seg_npt',npt,np.uint32)
    # conectores
    p,c=abre(t['connectors']); w('con_rid',p+base,np.uint32); w('con_id',h64(fld(c,'connector_id')),np.uint64); w('con_at',comb(fld(c,'at')).to_numpy(zero_copy_only=False),np.float64)
    # nomes: comum, por trecho
    nm=comb(t['names']); rules=fld(nm,'rules'); prim=ids_texto(fld(nm,'primary')); w('seg_nome',prim,np.uint32)
    p,c=abre(rules)
    if len(p):
        ok=pc.and_(pc.equal(fld(c,'variant'),'common'),pc.and_(pc.is_null(fld(c,'language')),pc.is_valid(fld(c,'between'))))
        okn=comb(pc.fill_null(ok,False)).to_numpy(zero_copy_only=False)
        c2=c.filter(pa.array(okn)); 
        if len(c2):
            b0,b1=betw(c2,0); w('nome_rid',p[okn]+base,np.uint32); w('nome_id',ids_texto(fld(c2,'value')),np.uint32); w('nome_b0',b0,np.float32); w('nome_b1',b1,np.float32)
    # limites de velocidade
    p,c=abre(t['speed_limits'])
    if len(p):
        ms=fld(c,'max_speed'); v=comb(pc.fill_null(fld(ms,'value'),0)).to_numpy(zero_copy_only=False).astype(float); u=comb(pc.fill_null(pc.equal(fld(ms,'unit').cast(pa.string()),'mph'),False)).to_numpy(zero_copy_only=False)
        v=np.where(u,np.rint(v*1.609),v); wh=fld(c,'when'); hd=cod(fld(wh,'heading'),['forward','backward'],2)
        cond=comb(pc.or_(pc.is_valid(fld(wh,'during')),pc.or_(pc.is_valid(fld(wh,'mode')),pc.or_(pc.is_valid(fld(wh,'vehicle')),pc.or_(pc.is_valid(fld(wh,'using')),pc.is_valid(fld(wh,'recognized'))))))).to_numpy(zero_copy_only=False)
        b0,b1=betw(c,0); k=(v>0)&(~cond)
        w('vel_rid',p[k]+base,np.uint32); w('vel_v',np.clip(v[k],0,255),np.uint8); w('vel_h',hd[k],np.uint8); w('vel_b0',b0[k],np.float32); w('vel_b1',b1[k],np.float32)
    # acesso
    p,c=abre(t['access_restrictions'])
    if len(p):
        tp=cod(fld(c,'access_type'),['allowed','denied','designated']); wh=fld(c,'when'); hd=cod(fld(wh,'heading'),['forward','backward'],2)
        md=comb(fld(wh,'mode')); temm=comb(pc.is_valid(md)).to_numpy(zero_copy_only=False)
        carro=np.zeros(len(p),bool); pp,cc=abre(md)
        if len(pp):
            q=comb(pc.is_in(cc.cast(pa.string()),CARRO)).to_numpy(zero_copy_only=False); carro[pp[q]]=True
        modo=np.where(~temm,0,np.where(carro,1,2))
        us=comb(fld(wh,'using')); rec=comb(fld(wh,'recognized')); vz=np.zeros(len(p),np.uint8)
        pp,cc=abre(rec)
        if len(pp): vz[pp]=1            # particular / autorizado
        pp,cc=abre(us)
        if len(pp): vz[pp]=2            # só para quem vai até lá
        cond=comb(pc.or_(pc.is_valid(fld(wh,'during')),pc.is_valid(fld(wh,'vehicle')))).to_numpy(zero_copy_only=False)
        b0,b1=betw(c,0); k=~cond&(modo<2)
        w('ace_rid',p[k]+base,np.uint32); w('ace_t',tp[k],np.uint8); w('ace_h',hd[k],np.uint8); w('ace_m',modo[k],np.uint8); w('ace_u',vz[k],np.uint8); w('ace_b0',b0[k],np.float32); w('ace_b1',b1[k],np.float32)
    # piso
    p,c=abre(t['road_surface'])
    if len(p):
        v=cod(fld(c,'value'),SURF,0); b0,b1=betw(c,0); w('pis_rid',p+base,np.uint32); w('pis_v',v,np.uint8); w('pis_b0',b0,np.float32); w('pis_b1',b1,np.float32)
    # marcas
    p,c=abre(t['road_flags'])
    if len(p):
        vals=comb(fld(c,'values')); mk=np.zeros(len(p),np.uint8); pp,cc=abre(vals); cd=cod(cc,FL)
        for j in range(len(FL)):
            q=pp[cd==j]; mk[q]|=(1<<j)
        b0,b1=betw(c,0); w('mar_rid',p+base,np.uint32); w('mar_v',mk,np.uint8); w('mar_b0',b0,np.float32); w('mar_b1',b1,np.float32)
    # rodovias
    p,c=abre(t['routes'])
    if len(p):
        net=pc.fill_null(fld(c,'network'),''); ref=pc.fill_null(fld(c,'ref'),'')
        br=comb(pc.match_substring_regex(ref,r'^BR-?\d{3}')).to_numpy(zero_copy_only=False); es=(~br)&comb(pc.match_substring_regex(ref,r'^(AC|AL|AM|AP|BA|CE|DF|ES|GO|MA|MG|MGC|LMG|AMG|CMG|MS|MT|PA|PB|PE|PI|PR|PRC|RJ|RN|RO|RR|RS|ERS|RSC|VRS|SC|SE|SP|SPA|SPI|TO)-? ?\d{2,4}[A-Z]?$')).to_numpy(zero_copy_only=False)
        k=br|es
        if k.any():
            b0,b1=betw(c,0); rr=comb(ref).filter(pa.array(k)); w('rod_rid',p[k]+base,np.uint32); w('rod_id',ids_texto(rr),np.uint32); w('rod_e',es[k],np.uint8); w('rod_b0',b0[k],np.float32); w('rod_b1',b1[k],np.float32)
    # conversões proibidas
    p,c=abre(t['prohibited_transitions'])
    if len(p):
        wh=fld(c,'when'); hd=cod(fld(wh,'heading'),['forward','backward'],2); fh=cod(fld(c,'final_heading'),['forward','backward'],2)
        md=comb(fld(wh,'mode')); temm=comb(pc.is_valid(md)).to_numpy(zero_copy_only=False); carro=np.zeros(len(p),bool); pp,cc=abre(md)
        if len(pp):
            q=comb(pc.is_in(cc.cast(pa.string()),CARRO)).to_numpy(zero_copy_only=False); carro[pp[q]]=True
        cond=comb(pc.or_(pc.is_valid(fld(wh,'during')),pc.or_(pc.is_valid(fld(wh,'vehicle')),pc.or_(pc.is_valid(fld(wh,'using')),pc.is_valid(fld(wh,'recognized')))))).to_numpy(zero_copy_only=False)
        k=~cond&(~temm|carro); seq=comb(fld(c,'sequence'))
        lens=comb(pc.fill_null(pc.list_value_length(seq),0)).to_numpy(zero_copy_only=False)
        pp,cc=abre(seq); ci=h64(fld(cc,'connector_id')); si=h64(fld(cc,'segment_id'))
        ini=np.zeros(len(p)+1,np.int64); ini[1:]=np.cumsum(lens)
        k1=k&(lens==1); i1=ini[:-1][k1]
        w('pro_rid',p[k1]+base,np.uint32); w('pro_h',hd[k1],np.uint8); w('pro_c',ci[i1],np.uint64); w('pro_s',si[i1],np.uint64); w('pro_f',fh[k1],np.uint8)
        k2=k&(lens==2); i2=ini[:-1][k2]
        w('pr2_rid',p[k2]+base,np.uint32); w('pr2_h',hd[k2],np.uint8); w('pr2_c1',ci[i2],np.uint64); w('pr2_s1',si[i2],np.uint64); w('pr2_c2',ci[i2+1],np.uint64); w('pr2_s2',si[i2+1],np.uint64); w('pr2_f',fh[k2],np.uint8)
    # placas de destino
    p,c=abre(t['destinations'])
    if len(p):
        L=t['destinations'].combine_chunks().to_pylist(); rr=[];tx=[];hh=[];fc=[];ts=[];tc=[];fh2=[]
        for i,l in enumerate(L):
            for d in l or []:
                refs=[];nom=[]
                for x in d['labels'] or []:
                    v=' '.join((x['value'] or '').split())
                    if not v: continue
                    if x['type'] in ('route_ref','toward_route_ref'):
                        if v not in refs: refs.append(v)
                    elif v not in nom: nom.append(v)
                nom=[z for z in nom if z not in refs]
                s=' / '.join(nom[:3]); r=' / '.join(refs[:2])
                txt=(r+' · '+s) if r and s else (r or s)
                if not txt: continue
                rr.append(i+base); tx.append(txt); hh.append({'forward':0,'backward':1}.get((d['when'] or {}).get('heading'),2)); fc.append(d['from_connector_id']); fh2.append({'forward':0,'backward':1}.get(d['final_heading'],2)); ts.append(d['to_segment_id']); tc.append(d['to_connector_id'])
        if rr:
            w('des_rid',rr,np.uint32); w('des_t',ids_texto(pa.array(tx)),np.uint32); w('des_h',hh,np.uint8); w('des_f',fh2,np.uint8); w('des_fc',h64(pa.array(fc,pa.string())),np.uint64); w('des_s',h64(pa.array(ts,pa.string())),np.uint64); w('des_tc',h64(pa.array(tc,pa.string())),np.uint64)
    if fi%60==0: print(fi,len(arqs),rid,len(lista),round(time.time()-t0),'s',flush=True)
# balsas que levam carro
import re, math, shapely
RUIM=re.compile(r'lancha|escuna|passeio|hidrov|r[aá]pida|passageir|\bbarcas?\b|catamar|moto|bote|turis|pedestre',re.I)
T=pq.read_table('agua.parquet').to_pylist(); nb=0; sid=[];np_=[];nm_=[];xy=[];crid=[];cidl=[];catl=[]
for r in T:
    n=(r['names'] or {}).get('primary') or ''
    if RUIM.search(n): continue
    if any(a['access_type']=='denied' and (not (a['when'] or {}).get('mode') or set(a['when']['mode'])&{'motor_vehicle','car','vehicle'}) for a in r['access_restrictions'] or []): continue
    g=shapely.from_wkb(r['geometry']); p=list(g.coords)
    L=sum(math.hypot((b[0]-a[0])*111.3*math.cos(math.radians(a[1])),(b[1]-a[1])*110.6) for a,b in zip(p,p[1:]))
    if L>45: continue
    sid.append(r['id']); np_.append(len(p)); nm_.append(n or 'Balsa'); xy+=p
    for c in r['connectors']: crid.append(rid); cidl.append(c['connector_id']); catl.append(c['at'])
    rid+=1; nb+=1
w('seg_id',h64(pa.array(sid,pa.string())),np.uint64); w('seg_cls',np.full(nb,11),np.uint8); w('seg_sub',np.full(nb,255),np.uint8); w('seg_npt',np_,np.uint32); w('pt',np.rint(np.array(xy)*1e7),np.int32)
w('seg_nome',ids_texto(pa.array(nm_)),np.uint32); w('con_rid',crid,np.uint32); w('con_id',h64(pa.array(cidl,pa.string())),np.uint64); w('con_at',catl,np.float64)
print('balsas',nb)
for f in files.values(): f.close()
nb=[s.encode() for s in lista]; o=np.zeros(len(nb)+1,np.uint32); o[1:]=np.cumsum([len(b) for b in nb]); o.tofile(SAI+'txt_off.bin'); open(SAI+'txt.bin','wb').write(b''.join(nb))
print('FIM segmentos',rid,'textos',len(lista),round(time.time()-t0),'s')
