# Endless Dead, by Kxinha and AltS2
"""Second half of modelos/pessoas.py, which runs it: blender -b --factory-startup -P modelos/reduzir.py -- NAME: cuts the hidden faces, lowers the detail and bakes everything into one small texture."""
import bpy,sys,os
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
name=sys.argv[sys.argv.index('--')+1]; HERE=os.path.dirname(os.path.abspath(__file__)); OUT=HERE+'/../build/pessoas/'; Z=np.load(OUT+name+'.npz'); parts=[str(q) for q in Z['parts']]; SIZE=512
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene; sc.render.engine='CYCLES'; sc.cycles.samples=1; sc.render.threads_mode='FIXED'; sc.render.threads=4
S=.1  # Decimetres to metres.
def pix(p): i=bpy.data.images.load(p,check_existing=True); a=np.empty(i.size[0]*i.size[1]*4,np.float32); i.pixels.foreach_get(a); return a.reshape(i.size[1],i.size[0],4)
data={p:dict(v=Z[p+'_v']*S,f=Z[p+'_f'],uv=Z[p+'_uv'],w=Z[p+'_w']) for p in parts}
if 'shoes' in data:
    v=data['shoes']['v']; jn=[str(k) for k in Z['jn']]
    for sd,sg in(('L',1),('R',-1)):
        a=Z['jv'][jn.index('foot.'+sd)]*S; k=Z['jv'][jn.index('shin.'+sd)]*S; m=(np.sign(v[:,0])==np.sign(a[0]))&(v[:,1]>a[1]+.012); t=(v[m,1]-a[1])/(k[1]-a[1]); c=a+(k-a)*t[:,None]; g=1-.30*np.clip((v[m,1]-a[1]-.012)/.03,0,1); v[m,0]=c[:,0]+(v[m,0]-c[:,0])*g; v[m,2]=c[:,2]+(v[m,2]-c[:,2])*g
# Eyebrows become paint on the skin.
b=data['body']; q=data['brow']; body_t=BVHTree.FromPolygons([Vector(x) for x in b['v']],[tuple(int(i) for i in t) for t in b['f']]); skin=pix(OUT+name+'_body.png').copy(); al=pix(OUT+name+'_browalpha.png')[...,0]; bc=pix(OUT+name+'_brow.png')[0,0,:3]; H,W=skin.shape[:2]; acc=np.zeros((H,W)); n=70
for t,uv in zip(q['f'],q['uv']):
    P=q['v'][t]; m=max(3,int(np.linalg.norm(P-P.mean(0),axis=1).max()/.00022))
    for i in range(m+1):
        for j in range(m+1-i):
            l=np.array([i,j,m-i-j])/m; u=l@uv; a=al[int(np.clip(u[1],0,.999)*al.shape[0]),int(np.clip(u[0],0,.999)*al.shape[1])]
            if a<.05: continue
            c,_,k,_=body_t.find_nearest(Vector(l@P)); tri=b['v'][b['f'][k]]; T=np.stack([tri[1]-tri[0],tri[2]-tri[0]],1); s=np.linalg.lstsq(T,np.array(c)-tri[0],rcond=None)[0]; z=np.array([1-s.sum(),*s])@b['uv'][k]; x,y=int(z[0]*W),int(z[1]*H); w=acc[max(y-1,0):y+1,max(x-1,0):x+1]; np.maximum(w,a,out=w)
skin[...,:3]=skin[...,:3]*(1-.85*acc[...,None])+bc*.85*acc[...,None]
im=bpy.data.images.new('skin',W,H); im.pixels.foreach_set(skin.ravel()); im.update()
def mat(p):
    m=bpy.data.materials.new(p); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); o=nt.nodes.new('ShaderNodeOutputMaterial'); e=nt.nodes.new('ShaderNodeEmission'); t=nt.nodes.new('ShaderNodeTexImage'); t.image=im if p=='body' else bpy.data.images.load(OUT+f'{name}_{p}.png'); nt.links.new(t.outputs[0],e.inputs[0]); nt.links.new(e.outputs[0],o.inputs[0]); return m
def make(n,d,f,uv,m=None):
    me=bpy.data.meshes.new(n); used=np.unique(f); re_=np.full(len(d['v']),-1); re_[used]=np.arange(len(used)); me.from_pydata(d['v'][used].tolist(),[],re_[f].tolist()); 
    if uv is not None: me.uv_layers.new(name='UV').data.foreach_set('uv',uv.reshape(-1).astype(np.float32))
    o=bpy.data.objects.new(n,me); sc.collection.objects.link(o); me.polygons.foreach_set('use_smooth',np.ones(len(f),bool)); w=d['w'][used]
    for k in range(17):
        i=np.flatnonzero(w[:,k]>.01)
        if len(i):
            g=o.vertex_groups.new(name=str(k))
            for j in i: g.add([int(j)],float(w[j,k]),'REPLACE')
    if m: me.materials.append(m)
    return o
shown=[p for p in parts if p!='brow']; mats={p:mat(p) for p in shown}; hi={p:make('hi_'+p,data[p],data[p]['f'],data[p]['uv'],mats[p]) for p in shown}
# What nobody can see from outside does not go to the light model.
V=[];F=[];o=0
for p in shown: V+=[Vector(x) for x in data[p]['v']]; F+=[tuple(int(i)+o for i in t) for t in data[p]['f']]; o+=len(data[p]['v'])
allt=BVHTree.FromPolygons(V,F); rs=np.random.RandomState(1).normal(size=(26,3)); rs/=np.linalg.norm(rs,axis=1)[:,None]
def seen(d):
    out=[]
    for t in d['f']:
        P=d['v'][t]; n=np.cross(P[1]-P[0],P[2]-P[0]); n/=np.linalg.norm(n)+1e-12; c=P.mean(0)+n*.0015; free=0
        for r in rs:
            if r@n<.15: continue
            if allt.ray_cast(Vector(c),Vector(r),1.0)[0] is None: free+=1
        out.append(free>=1)
    return np.array(out)
def grow(d,k,n):
    _,q=np.unique(np.round(d['v'],5),axis=0,return_inverse=True); q=q.reshape(-1); f=q[d['f']]
    for _ in range(n): on=np.zeros(q.max()+1,bool); on[f[k]]=True; k=k|on[f].any(1)
    return k
first_={p:seen(data[p]) for p in shown}
keep={p:grow(data[p],first_[p],{'body':3,'clothes':2,'shoes':1}.get(p,1)) for p in shown}; print({p:(len(k),int(k.sum())) for p,k in keep.items()})
# The skin that continues under the clothes sinks a little, so it never comes out through them.
d=data['body']; k0=grow(d,first_['body'],0); vis=np.zeros(len(d['v']),bool); vis[d['f'][k0]]=True; nn=np.zeros_like(d['v']); c=np.cross(d['v'][d['f'][:,1]]-d['v'][d['f'][:,0]],d['v'][d['f'][:,2]]-d['v'][d['f'][:,0]])
for i in range(3): np.add.at(nn,d['f'][:,i],c)
nn/=np.linalg.norm(nn,axis=1)[:,None]+1e-12; sunk=d['v'].copy(); hidden=~vis&(d['w'][:,2]<.9); sunk[hidden]-=nn[hidden]*np.where(d['v'][hidden][:,1:2]>Z['jv'][[str(q) for q in Z['jn']].index('arm.L')][1]*S-.03,.016,.009); data['body']=dict(d,v=sunk)
low=[]
def add(n,p,mask,budget,src):
    d=data[p]; f=d['f'][mask]
    if len(f)<4: return
    if n=='hair': return wig(d,budget)
    uv=d['uv'][mask]
    o=make(n,d,f,uv); bpy.context.view_layer.objects.active=o; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.remove_doubles(threshold=.0004); bpy.ops.object.mode_set(mode='OBJECT')
    m=o.modifiers.new('d','DECIMATE'); m.ratio=min(1,budget/max(1,len(o.data.polygons))); m.use_symmetry=p in('body',) and n=='head'; m.symmetry_axis='X'; bpy.ops.object.modifier_apply(modifier='d'); low.append((o,src,n)); print(n,len(f),'->',len(o.data.polygons))
def wig(d,budget):  # Loose strands become one closed shell.
    o=make('hair',d,d['f'],None); o.vertex_groups.clear(); bpy.context.view_layer.objects.active=o; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    m=o.modifiers.new('s','SOLIDIFY'); m.thickness=.007; m.offset=0; bpy.ops.object.modifier_apply(modifier='s'); m=o.modifiers.new('r','REMESH'); m.mode='VOXEL'; m.voxel_size=.0055; bpy.ops.object.modifier_apply(modifier='r'); m=o.modifiers.new('l','SMOOTH'); m.factor=.5; m.iterations=4; bpy.ops.object.modifier_apply(modifier='l')
    me=o.data; me.calc_loop_triangles(); v=np.array([q.co for q in me.vertices]); f=np.array([t.vertices for t in me.loop_triangles]); own=BVHTree.FromPolygons([Vector(q) for q in v],[tuple(int(i) for i in t) for t in f]); k=[]
    for t in f:
        P=v[t]; q=np.cross(P[1]-P[0],P[2]-P[0]); q/=np.linalg.norm(q)+1e-12; c=Vector(P.mean(0)+q*.002); k.append(any(z@q>.15 and own.ray_cast(c,Vector(z),1.)[0] is None and body_t.ray_cast(c,Vector(z),1.)[0] is None for z in rs))
    k=grow(dict(v=v,f=f),np.array(k),1); bpy.data.objects.remove(o); w=np.zeros((len(v),17)); neck=Z['jv'][[str(q) for q in Z['jn']].index('neck')][1]*S; t=np.clip((v[:,1]-neck+.10)/.10,0,1); w[:,2]=t; w[:,1]=1-t; o=make('hair',dict(v=v,w=w),f[k],None); o.data.uv_layers.new(name='UV'); bpy.context.view_layer.objects.active=o; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    m=o.modifiers.new('d','DECIMATE'); m.ratio=min(1,budget/len(o.data.polygons)); bpy.ops.object.modifier_apply(modifier='d'); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=1.4,island_margin=.004); bpy.ops.object.mode_set(mode='OBJECT'); low.append((o,['hair'],'hair')); print('hair',len(f),'->',len(o.data.polygons))
bd=data['body']; dom=bd['w'][bd['f']].sum(1); part_of=dom.argmax(1); isH=np.isin(part_of,(0,1,2))&(bd['v'][bd['f']].mean(1)[:,1]>Z['jv'][[str(q) for q in Z['jn']].index('arm.L')][1]*S-.12); hand=np.isin(part_of,(13,14)); K=keep['body']
Bud=dict(head=540,hands=150,arms=110,clothes=680,shoes=130,hair=260,eyes=24,hat=90)
hasskin=K&~isH&~hand
add('head','body',K&isH,Bud['head'],['body','eyes']); add('hands','body',K&hand,Bud['hands'],['body']); add('arms','body',hasskin,min(Bud['arms'],max(16,int(hasskin.sum()*.12))),['body']); add('eyes','eyes',keep['eyes'],Bud['eyes'],['eyes'])
for p in('clothes','shoes','hair','hat'):
    if p in parts: add(p,p,keep[p],Bud[p],[p])
# One sheet for everything, with more room for the face.
bpy.ops.object.select_all(action='DESELECT')
for o,_,n in low: o.select_set(True)
bpy.context.view_layer.objects.active=low[0][0]
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.average_islands_scale(); bpy.ops.object.mode_set(mode='OBJECT')
for o,_,n in low:
    k={'head':2.6,'eyes':2.6,'hair':1.3,'hands':1.1}.get(n,1); u=np.empty(len(o.data.loops)*2,np.float32); o.data.uv_layers[0].data.foreach_get('uv',u); o.data.uv_layers[0].data.foreach_set('uv',u*k)
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(margin=.006,rotate=True); bpy.ops.object.mode_set(mode='OBJECT')
img=bpy.data.images.new('bake',SIZE,SIZE); bm=bpy.data.materials.new('low'); bm.use_nodes=True; t=bm.node_tree.nodes.new('ShaderNodeTexImage'); t.image=img; bm.node_tree.nodes.active=t
first=True
for o,src,n in low:
    o.data.materials.clear(); o.data.materials.append(bm); bpy.ops.object.select_all(action='DESELECT'); [hi[s].select_set(True) for s in src]; o.select_set(True); bpy.context.view_layer.objects.active=o
    for p in hi: hi[p].hide_render=p not in src
    for q2,_,_ in low: q2.hide_render=q2 is not o
    bpy.ops.object.bake(type='EMIT',use_selected_to_active=True,cage_extrusion=.012 if n!='hair' else .02,max_ray_distance=.05,use_clear=first,margin=0); first=False
    if n=='head': face_=np.empty(SIZE*SIZE*4,np.float32); img.pixels.foreach_get(face_); face_=face_.reshape(SIZE,SIZE,4)[...,:3].sum(-1)>.012
col=np.empty(SIZE*SIZE*4,np.float32); img.pixels.foreach_get(col); col=col.reshape(SIZE,SIZE,4)
bad=col[...,:3].sum(-1)<.012; c3=col[...,:3].copy()  # Missed rays and the empty space take the colour of the neighbours.
for _ in range(40):
    if not bad.any(): break
    a=np.zeros_like(c3); w_=np.zeros(bad.shape)
    for dy in(-1,0,1):
        for dx in(-1,0,1): g=np.roll(~bad,(dy,dx),(0,1)); a+=np.roll(c3,(dy,dx),(0,1))*g[...,None]; w_+=g
    z=bad&(w_>0); c3[z]=a[z]/w_[z][:,None]; bad&=~z
near=np.stack([np.roll(c3,(dy,dx),(0,1)) for dy in(-2,-1,0,1,2) for dx in(-2,-1,0,1,2)]); mid=np.median(near,0); speck=face_&(c3.mean(-1)-mid.mean(-1)>.10); c3[speck]=mid[speck]  # Light specks at the edge of eyes and lips.
col[...,:3]=c3
# Soft contact shadows of the full model.
for p in hi: hi[p].hide_render=True
for o,_,_ in low: o.hide_render=False
sc.cycles.samples=24; sc.world=bpy.data.worlds.new('w'); sc.world.light_settings.distance=.12; bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o,_,_ in low]; bpy.context.view_layer.objects.active=low[0][0]; bpy.ops.object.join(); o=low[0][0]
bpy.ops.object.bake(type='AO',use_selected_to_active=False,use_clear=True,margin=6); ao=np.empty(SIZE*SIZE*4,np.float32); img.pixels.foreach_get(ao); ao=ao.reshape(SIZE,SIZE,4)[...,:1]
np.save(OUT+name+'_tex.npy',col[...,:3]*(.55+.45*ao))
me=o.data; me.calc_loop_triangles(); P=np.array([v.co for v in me.vertices]); N=np.array([v.normal for v in me.vertices]); w=np.zeros((len(P),17)); names={g.index:int(g.name) for g in o.vertex_groups}
for v in me.vertices:
    for g in v.groups: w[v.index,names[g.group]]+=g.weight
uv=me.uv_layers[0].data; new={};I=[]
for t in me.loop_triangles:
    for l,v in zip(t.loops,t.vertices):
        k=(v,round(uv[l].uv[0],5),round(uv[l].uv[1],5)); I.append(new.setdefault(k,len(new)))
ks=list(new); vi=[k[0] for k in ks]; np.savez(OUT+name+'_low.npz',P=P[vi],N=N[vi],W=w[vi],UV=np.array([[k[1],1-k[2]] for k in ks]),I=np.array(I)); print('DONE',name,len(ks),'vertices',len(I)//3,'triangles')
