# Endless Dead, by Kxinha and AltS2
"""Makes the people of assets/ from the MakeHuman library (CC0): body, face, clothes, hair and skin made by artists.

    python3 modelos/pessoas.py MAKEHUMAN BLENDER [NAME...]

MAKEHUMAN is a folder with "src", a clone of github.com/makehumancommunity/makehuman, and "a", the contents of
makehuman_system_assets_cc0.zip (static.makehumancommunity.org). BLENDER is the program, 5.x. Each person passes by
modelos/reduzir.py, which lowers the detail, and ends in assets/NAME.glb. The game never runs this.
"""
import glob,io,json,os,re,struct,subprocess,sys
import numpy as np
from PIL import Image
CLOSED=1
BONES=["pelvis","spine","head","thigh.R","shin.R","foot.R","arm.R","forearm.R","thigh.L","shin.L","foot.L","arm.L","forearm.L","hand.R","hand.L","toe.R","toe.L"]
HERE=os.path.dirname(os.path.abspath(__file__)); MH=(sys.argv[1] if len(sys.argv)>1 else '.')+'/'; D=MH+'src/makehuman/data/'; T=D+'targets/'; A=MH+'a/'; OUT=HERE+'/../build/pessoas/'
def obj(path):
    v=[];vt=[];f=[];g='';keep=[]
    for l in open(path):
        p=l.split()
        if not p: continue
        if p[0]=='v': v.append([float(q) for q in p[1:4]])
        elif p[0]=='vt': vt.append([float(q) for q in p[1:3]])
        elif p[0]=='g': g=p[1] if len(p)>1 else ''
        elif p[0]=='f': f.append([tuple(int(q or 0)-1 for q in (c.split('/')+['0'])[:2]) for c in p[1:]]); keep.append(g)
    return np.array(v),np.array(vt),f,keep
def target(v,name,w):
    for l in open(T+name+'.target'):
        if l[0]=='#' or not l.strip(): continue
        p=l.split(); v[int(p[0])]+=np.array([float(q) for q in p[1:4]])*w
def tris(f): return [(a[0],a[i],a[i+1]) for a in f for i in range(1,len(a)-1)]
def ours(n):
    s='.L' if n.endswith('.L') else '.R' if n.endswith('.R') else ''; k=n.split('.')[0]
    for pre,b in(('upperarm','arm'),('lowerarm','forearm'),('wrist','hand'),('metacarpal','hand'),('finger','hand'),('upperleg','thigh'),('lowerleg','shin'),('foot','foot'),('toe','toe')):
        if k.startswith(pre): return b+s
    if k in('root','spine05') or k.startswith('pelvis'): return 'pelvis'
    if k.startswith('spine') or k in('breast','clavicle','shoulder01'): return 'spine'
    return 'head' if k!='neck01' else 'neck01'
def fit(path,V):
    rows=[];scale=[1,1,1];mode='';gone=set()
    for l in open(path):
        p=l.split()
        if not p or p[0][0]=='#': continue
        if p[0] in('x_scale','y_scale','z_scale'): i='xyz'.index(p[0][0]); scale[i]=abs(V[int(p[1])][i]-V[int(p[2])][i])/float(p[3]); continue
        if p[0]=='verts' or p[0]=='verts:': mode='v'; continue
        if p[0]=='delete_verts': mode='d'; continue
        if mode=='v' and re.match(r'-?\d',p[0]):
            rows.append(([int(p[0])]*3,[1,0,0],[0,0,0]) if len(p)==1 else ([int(q) for q in p[:3]],[float(q) for q in p[3:6]],[float(q) for q in p[6:9]] if len(p)>6 else [0,0,0]))
        elif mode=='d' and re.match(r'\d',p[0]):
            i=0
            while i<len(p):
                if i+2<len(p) and p[i+1]=='-': gone.update(range(int(p[i]),int(p[i+2])+1)); i+=3
                else: gone.add(int(p[i])); i+=1
        elif mode=='d' and not re.match(r'[-\d]',p[0]): mode=''
    I=np.array([r[0] for r in rows]);W=np.array([r[1] for r in rows]);O=np.array([r[2] for r in rows])*np.array(scale)
    return np.einsum('ij,ijk->ik',W,V[I])+O,I,W,gone
# ---- textures
def load(p,n=1024): return np.asarray(Image.open(p).convert('RGBA').resize((n,n),Image.LANCZOS))/255.
def hx(h): return np.array([int(h[i:i+2],16)/255 for i in(0,2,4)])
def recolor(a,mask,c,ref): l=a[...,:3].mean(-1,keepdims=True)/ref; return np.where(mask[...,None],np.clip(hx(c)*l,0,1),a[...,:3])
def cloth(name,look):
    f=A+f'clothes/{name}/{name}_diffuse.png'; a=load(f); n=1024; s=n/500; k=a[...,:3].copy(); r=lambda *q:tuple(int(x*s) for x in q)
    yy,xx=np.mgrid[:n,:n]/s; c=look.get('shirt')
    def patch(x0,y0,x1,y1,dx,dy): x0,y0,x1,y1,dx,dy=r(x0,y0,x1,y1,dx,dy); k[y0:y1,x0:x1]=k[y0+dy:y1+dy,x0+dx:x1+dx]
    if name=='female_casualsuit01': patch(241,222,277,242,50,1)  # The leather label looks like bare skin.
    if name in('female_casualsuit01','female_casualsuit02'):
        patch(355,75,437,157,-85,0); o=(k[...,0]>k[...,2]*1.15)&((yy<213)|(xx>362)); shirt=(yy<213)|((xx>362)&(yy>280)&(yy<430)); k[o]=np.array([.12,.25,.45])
        if c: a[...,:3]=k; k=recolor(a,shirt,c,.36)
    if name=='male_casualsuit02':
        patch(245,50,315,118,0,68); o=(k[...,0]>k[...,2]*1.15)&((yy<205)|(xx>395)); k[o]=np.array([.12,.25,.45])
        if c: a[...,:3]=k; k=recolor(a,(yy<205)|(xx>388),c,.36)
    if name=='male_casualsuit06':
        for b in((215,55,312,105),(98,55,148,85),(365,75,378,90)): x0,y0,x1,y1=r(*b); q=k[y0:y1,x0:x1]; g=q.min(-1); m=(q.max(-1)-g>.03)|(g<.80); q[m]=np.array([.845,.845,.84])
        if c: a[...,:3]=k; k=recolor(a,yy<215,c,.845)
    if name=='male_casualsuit03' and c: k=recolor(a,(k[...,0]>k[...,2]*1.05)|(k.max(-1)<.25),c,.30)
    if name in('male_casualsuit04','female_sportsuit01'): # No logo and no team colours.
        m=(yy<212)|((xx>345)&(yy>270)&(name[0]=='f')); blue=(k[...,2]>k[...,0]*1.9)&(k[...,2]<.72)&(k[...,2]>.45); base=np.median(k[m&blue],0); k[m&~blue]=base*(1+.10*(np.random.default_rng(3).random((n,n))[m&~blue][:,None]-.5)); k=recolor(k,m,c,base.mean())
    if name=='male_elegantsuit01': k=spread(k,a[...,3])
    if name=='male_worksuit01': k=np.where((k[...,2]>k[...,0]*1.15)[...,None],k*np.array([.62,.72,.70]),k*.93)
    ao=A+f'clothes/{name}/{name}_ao.png'
    if os.path.exists(ao): k=k*(.35+.65*load(ao)[...,:3])
    return k
def spread(a,al):  # Paints the see-through texels with the nearest colour, so a solid mesh has no holes.
    im=np.where((al>.5)[...,None],a,0);w=(al>.5).astype(float)
    mean=(im.sum((0,1))/max(w.sum(),1)); out=np.where((al>.5)[...,None],a,mean*.85); return out
def hair(name,c,ref=.28):
    a=load(glob.glob(A+f'hair/{name}/*_diffuse.png')[0]); k=spread(a[...,:3],a[...,3]); l=k.mean(-1,keepdims=True); l=l/np.median(l[a[...,3]>.5]); return np.clip(hx(c)*(.45+.55*np.clip(l,.3,2.2)),0,1)
W0=json.load(open(D+'rigs/default_weights.mhw'))['weights']; J0=json.load(open(D+'rigs/default.mhskel'))['joints']
def about(axis,deg):
    a=np.radians(deg); x,y,z=axis/(np.linalg.norm(axis)+1e-12); K=np.array([[0,-z,y],[z,0,-x],[-y,x,0]]); return np.eye(3)+np.sin(a)*K+(1-np.cos(a))*K@K
# ---- zombies. The wounds are the art of "sohh" and "naim_abbassi" (CC0), the runs are ambientCG photos (CC0).
Z=os.environ.get('ZUMBI','')+'/'
def crop(im,x0,y0,x1,y1): h,w=im.shape[:2]; return im[int(y0*h):int(y1*h),int(x0*w):int(x1*w)]
def feather(h,w,p=2.4): y,x=np.mgrid[-1:1:h*1j,-1:1:w*1j]; return np.clip(2.2*(1-(abs(x)**p+abs(y)**p)),0,1)
def decals():
    s=np.asarray(Image.open(Z+'mhz/s3/skins/sohh_female_zombie_skin/sohh_Zombie_Female_diffuse.png').convert('RGB'))/255.; n=np.asarray(Image.open(Z+'mhz/s3/skins/naim_abbassi_zombie_skin/Zombie.png').convert('RGB'))/255.; out={}
    def wound(k,im,low,high):
        far=np.sqrt(((im-np.median(im,(0,1)))**2).sum(-1)); red=im[...,0]-im[...,1:].mean(-1); a=np.clip((np.maximum(far,red)-low)/(high-low),0,1)*feather(*far.shape); a=a*np.clip((.52-im[...,1])/.16,0,1) if k=='claw' else a; out[k]=np.dstack([im*np.array([.62,.45,.45]),a])
    wound('hole',crop(s,.365,.27,.505,.53),.20,.40); wound('slash',crop(s,.205,.555,.335,.70),.18,.38); wound('gut',crop(n,.245,.365,.505,.535),.10,.25); wound('claw',crop(n,.325,.08,.51,.28),.42,.66)
    for k,f in(('run','001'),('grime','003')):
        a=np.asarray(Image.open(Z+f'leak/Leaking{f}/Leaking{f}_1K-PNG_Opacity.png').convert('L'))/255.; out[k]=a
    return out
def stain(a,c,part,power=.8):
    b=a[:,int(part*a.shape[1]):int((part+.4)*a.shape[1])]; h,w=b.shape; y,x=np.mgrid[0:1:h*1j,-1:1:w*1j]; low=np.asarray(Image.fromarray((b*255).astype(np.uint8)).resize((12,9),Image.BOX).resize((w,h),Image.BICUBIC))/255.
    edge=1-(abs(x)/(.92-.45*np.clip(y-.25,0,1)))**2.2-np.where(y<.28,((.28-y)/.26)**2,((y-.28)/.72)**2)  # A drop: round above, long below.
    k=np.clip(1.5*edge+1.1*(b-.55)+.7*(low-.4),0,1)*np.clip(edge*4+.6,0,1); wet=np.clip(1.4*edge*b,0,1)[...,None]
    return np.dstack([np.array(c)*(.62+.55*wet),np.clip(k,0,1)*.93])
def rot(sk,L):
    q=L['zombie']; r=lambda p:np.asarray(Image.open(p).convert('RGB').resize((2048,2048),Image.LANCZOS))/255.
    base=r(glob.glob(A+'skins/young_caucasian_female/*diffuse*.png')[0]); dead=r(Z+'mhz/s3/skins/sohh_female_zombie_skin/sohh_Zombie_Female_diffuse.png'); ratio=np.clip((dead+.03)/(base+.03),.05,1.5)
    if q.get('flip'): # The sheet mirrors the face top to bottom and the trunk left to right.
        m=ratio.copy(); y0,y1=int(.18*2048),int(.855*2048); m[y0:y1,1310:]=ratio[y0:y1,1310:][::-1]; ratio=m
    k=sk*ratio**q['rot']; g=k.mean(-1,keepdims=True); k=g+(k-g)*q.get('sat',.75); k=k*(1-q.get('pale',0))+q.get('pale',0)*np.array([.50,.51,.46])*(.55+1.1*g); k=np.clip(k*np.array(q['tint']),0,1); k[1751:,1536:1915]=k[1751:,1536:1915]*.12+np.array([.075,.018,.018]); k[738:942,:328]=np.array([.13,.035,.035]); return k  # Dark inside of the mouth.
def close_hands(V):
    """Hands closed in a loose fist: they hold a handle, and look at rest without one."""
    for sd in'LR':
        at=lambda b,e='head':V[J0[f'{b}.{sd}____{e}']].mean(0)
        across=at('finger2-1')-at('finger5-1'); thumb=at('finger1-3','tail'); ahead=at('finger3-2')-at('finger3-1'); ahead/=np.linalg.norm(ahead); knuckle=at('finger3-2'); moved=V.copy()
        for f,turns in((1,(12,28,42)),(2,(56,82,50)),(3,(60,84,50)),(4,(64,84,50)),(5,(68,84,50))):
            heads=[at(f'finger{f}-{k}') for k in(1,2,3)]; tip=at(f'finger{f}-3','tail'); side=np.eye(3)
            if f==1: axis=np.cross(tip-heads[0],knuckle-heads[0]); s=1
            else:
                d=(heads[1]-heads[0])/np.linalg.norm(heads[1]-heads[0]); axis=across; s=min((1,-1),key=lambda q:np.linalg.norm(about(across,40*q)@(tip-heads[0])+heads[0]-thumb)); side=about(np.cross(d,ahead),.8*np.degrees(np.arccos(np.clip(d@ahead,-1,1))))
            M=np.eye(4)
            for k in range(3):
                R=np.eye(4); R[:3,:3]=about(axis,s*turns[k]*CLOSED)@(side if k==0 else np.eye(3)); R[:3,3]=heads[k]-R[:3,:3]@heads[k]; M=M@R
                rows=np.array(W0[f'finger{f}-{k+1}.{sd}']); n=rows[:,0].astype(int); w=rows[:,1]; moved[n]+=w[:,None]*(V[n]@M[:3,:3].T+M[:3,3]-V[n])
        V[:]=moved
def person(name,L):
    global CLOSED
    CLOSED=.42 if 'zombie' in L else 1
    os.makedirs(OUT,exist_ok=True); V,VT,F,G=obj(D+'3dobjs/base.obj'); V=V.copy(); g=L['sex']; old=L.get('old',0)
    for eth,e in L['race'].items():
        for age,w in(('young',1-old),('old',old)):
            if w*e>0: target(V,f'macrodetails/{eth}-{g}-{age}',w*e)
    for (mu,we),w in L['build'].items():
        for age,q in(('young',1-old),('old',old)):
            if w*q>0: target(V,f'macrodetails/universal-{g}-{age}-{mu}muscle-{we}weight',w*q)
    for t,w in {**dict([('eyebrows/eyebrows-angle-up',.6),('eyebrows/eyebrows-trans-up',.35),('mouth/mouth-angles-up',.35),('eyes/*-eye-height2-incr',.35)]),**L.get('face',{})}.items():
        for q in ([t.replace('*','l'),t.replace('*','r')] if '*' in t else [t]): target(V,q,w)
    close_hands(V)
    B=np.zeros((len(V),17))
    for b,rows in W0.items():
        k=ours(b); r=np.array(rows); i=r[:,0].astype(int)
        if k=='neck01': B[i,1]+=r[:,1]*.5; B[i,2]+=r[:,1]*.5
        else: B[i,BONES.index(k)]+=r[:,1]
    s=B.sum(1); B[s>0]/=s[s>0][:,None]; B[s==0,1]=1
    jn=lambda k:V[J0[k]].mean(0); J=dict(pelvis=jn('spine05____head'),spine=jn('spine03____head'),head=jn('head____head'),neck=jn('neck01____head'))
    for sd in'LR':
        for b,k in(('arm','upperarm01'),('forearm','lowerarm01'),('hand','wrist'),('thigh','upperleg01'),('shin','lowerleg01'),('foot','foot'),('toe','toe2-1')): J[b+'.'+sd]=jn(f'{k}.{sd}____head')
    # The library leaves the arms short. Real ones, as in the body of the game: .1735 and .1545 of the height.
    tall=V[:13380,1].max()-V[:13380,1].min(); grow=np.zeros_like(V); armw=B[:,[BONES.index(q) for q in('arm.L','arm.R','forearm.L','forearm.R','hand.L','hand.R')]]
    for n,sd in enumerate('LR'):
        a,b,c=(J[q+'.'+sd].copy() for q in('arm','forearm','hand')); u=(b-a); f=(c-b); lu,lf=np.linalg.norm(u),np.linalg.norm(f); u/=lu; f/=lf; mu,mf=.1735*tall-lu,.1545*tall-lf
        d=lambda p:np.clip((p-a)@u/lu,0,1)[...,None]*u*mu+np.clip((p-b)@f/lf,0,1)[...,None]*f*mf
        grow+=d(V)*armw[:,[n,n+2,n+4]].sum(1)[:,None]; J['forearm.'+sd]=b+u*mu; J['hand.'+sd]=c+u*mu+f*mf
    V+=grow
    out={};parts=[];gone=set()
    def part(n,v,vt,f,w,tex): 
        parts.append(n); out[n+'_v']=v; out[n+'_f']=np.array([[c[0] for c in t] for t in f]); out[n+'_uv']=np.array([[vt[c[1]] for c in t] for t in f]); out[n+'_w']=w; Image.fromarray((np.clip(tex,0,1)*255).astype(np.uint8)).save(OUT+f'{name}_{n}.png')
    def wear(n,folder,tex):
        m=glob.glob(A+folder+'/*.mhclo')[0]; v,I,w,go=fit(m,V)
        if n=='hair': y=J['neck'][1]; low=v[:,1]<y; v[low,1]=y+(v[low,1]-y)*L.get('hairlength',1)
        _,vt,f,_=obj(glob.glob(A+folder+'/*.obj')[0]); b=np.einsum('ij,ijk->ik',np.clip(w,0,None),B[I]); b/=b.sum(1)[:,None]+1e-9; gone.update(go); part(n,v,vt,tris(f),b,tex)
    wear('clothes','clothes/'+L['clothes'],cloth(L['clothes'],L)); 
    if L.get('shoes'): wear('shoes','clothes/'+L['shoes'],load(A+f"clothes/{L['shoes']}/{L['shoes']}_diffuse.png")[...,:3])
    if L.get('hair'): wear('hair','hair/'+L['hair'],hair(L['hair'],L['haircolor']))
    if L.get('hat'): wear('hat','clothes/fedora01',load(A+'clothes/fedora01/fedora_diffuse.png')[...,:3]*hx(L['hat'])*1.6)
    q=glob.glob(A+f"eyebrows/{L['brow']}/*.png")[0]; e=load(q,512); wear('brow','eyebrows/'+L['brow'],np.broadcast_to(hx(L.get('browcolor',L['haircolor']))*.8,(512,512,3))); e=e.copy(); e[...,3]*=L.get('browsoft',1); Image.fromarray((e[...,3]*255).astype(np.uint8)).save(OUT+f'{name}_browalpha.png')
    v,I,w,_=fit(D+'eyes/low-poly/low-poly.mhclo',V); _,vt,f,_=obj(D+'eyes/low-poly/low-poly.obj'); part('eyes',v,vt,tris(f),np.eye(17)[np.full(len(v),2)],load(D+'eyes/materials/brown_eye.png',512)[...,:3]*(.35 if 'zombie' in L else 1)+(np.array([.50,.49,.42]) if 'zombie' in L else 0))
    bf=tris([c for c,k in zip(F,G) if k=='body']); sk=load(glob.glob(A+f"skins/{L['skin']}/*diffuse*.png")[0],2048)[...,:3]*np.array(L.get('skintint',(1,1,1)))
    if 'zombie' in L:
        sk=rot(sk,L); D0=decals(); y={k:J[k][1]*.1 for k in J}; todo=[]
        for i,(kind,x,yy,w,h,side,*c) in enumerate(L['zombie']['marks']):
            im=stain(D0[kind],c[0],c[1]) if kind in('run','grime') else D0[kind]; Image.fromarray((np.clip(im,0,1)*255).astype(np.uint8),'RGBA').save(OUT+f'{name}_mark{i}.png'); todo.append([x,yy*V[:13380,1].max()*.1+(1-yy)*V[:13380,1].min()*.1,w,h,side,int(kind in('run','grime'))])
        json.dump(todo,open(OUT+name+'_marks.json','w'))
    part('body',V,VT,bf,B,sk); out['covered']=np.isin(np.arange(len(V)),list(gone))
    out['parts']=np.array(parts); out['jn']=np.array(list(J)); out['jv']=np.array([J[k] for k in J]); np.savez(OUT+name+'.npz',**out); print(name,'ok',flush=True)
av='average'
soft={'chin/chin-width-decr':.5,'nose/nose-scale-horiz-decr':.4,'nose/nose-scale-vert-decr':.3,'mouth/mouth-upperlip-volume-incr':.5,'mouth/mouth-lowerlip-volume-incr':.5}
DRY,WET,MUD=(.17,.035,.028),(.27,.028,.022),(.13,.10,.065)
slack={'expression/units/caucasian/mouth-open':.55,'cheek/*-cheek-volume-decr':.7,'eyes/*-eye-push1-in':.5}
gaunt={**slack,'expression/units/caucasian/mouth-open':.8,'cheek/*-cheek-volume-decr':1,'cheek/*-cheek-inner-decr':.6,'head/head-fat-decr':.8}
def Zb(rot,tint,*marks,**k): return dict(rot=rot,tint=tint,marks=list(marks),**k)
G={
'zombie1':dict(sex='male',race={'caucasian':1},old=.1,build={(av,av):.8,(av,'max'):.2},face={**slack,'head/head-oval':.5},clothes='male_casualsuit04',shirt='9a968a',shoes='shoes01',hair='short04',haircolor='3b2a1d',brow='eyebrow001',skin='young_caucasian_male',zombie=Zb(.85,(.90,.97,.88),('run',-.10,.74,.20,.42,1,WET,.05),('run',-.10,.74,.18,.30,-1,WET,.4),('hole',-.11,.80,.13,.17,1),sat=.55)),
'zombie2':dict(sex='male',race={'caucasian':.6,'asian':.4},old=.4,build={('min',av):.6,(av,av):.4},face={**gaunt},clothes='male_elegantsuit01',shoes='shoes04',hair='short01',haircolor='2a2522',brow='eyebrow004',skin='middleage_caucasian_male',zombie=Zb(1,(.90,.95,.86),('run',0,.70,.26,.46,1,DRY,.02),('slash',.10,.62,.20,.22,1),sat=.6)),
'zombie3':dict(sex='male',race={'caucasian':.9,'african':.1},old=.4,build={('min','max'):.8,(av,'max'):.2},face={**slack,'head/head-round':.6,'head/head-fat-incr':.7},clothes='male_worksuit01',shoes='shoes04',haircolor='2b211b',brow='eyebrow002',skin='middleage_caucasian_male',zombie=Zb(1,(.90,.96,.82),('run',0,.55,.42,.52,1,WET,.1),('hole',.02,.60,.22,.34,1),('run',0,.76,.22,.26,1,DRY,.3))),
'zombie4':dict(sex='male',race={'caucasian':1},old=.9,build={('min','min'):.7,('min',av):.3},face={**gaunt,'nose/nose-scale-vert-decr':.4},clothes='male_casualsuit01',shoes='shoes06',haircolor='6b675f',brow='eyebrow004',browsoft=.4,skin='old_caucasian_male',zombie=Zb(1.5,(.74,.80,.62),('run',0,.70,.30,.40,1,DRY,.3),('claw',.03,.68,.26,.28,1),sat=.5)),
'zombie5':dict(sex='female',race={'caucasian':1},old=.05,browsoft=.5,build={('min',av):.8,(av,av):.2},face={**slack,'head/head-oval':.5},clothes='female_sportsuit01',shirt='7d8a92',shoes='shoes05',hair='long01',hairlength=.6,haircolor='3a2c20',brow='eyebrow009',skin='young_caucasian_female',zombie=Zb(1,(.95,.97,.92),('run',.02,.72,.20,.36,1,WET,.3),('hole',.05,.60,.13,.20,1))),
'zombie6':dict(sex='female',race={'caucasian':1},old=.85,browsoft=.4,build={('min',av):.6,('min','max'):.4},face={**gaunt},clothes='female_elegantsuit01',shoes='shoes04',hair='ponytail01',haircolor='5f5b53',brow='eyebrow009',skin='old_caucasian_female',zombie=Zb(1.2,(.84,.90,.76),('run',0,.70,.24,.40,1,DRY,.5),('slash',-.08,.60,.18,.2,1),sat=.55)),
'zombie7':dict(sex='male',race={'african':1},old=.1,build={(av,av):.6,('max',av):.4},face={**slack,'head/head-oval':.4},clothes='male_casualsuit06',shirt='8d8a80',shoes='shoes05',hair='afro01',haircolor='1b1613',brow='eyebrow003',skin='young_african_male',zombie=Zb(.9,(.92,.96,.92),('run',.06,.68,.26,.40,1,WET,.15),('claw',.05,.71,.22,.24,1),('run',0,.64,.36,.42,-1,WET,.3),('claw',0,.70,.26,.28,-1),sat=.45,pale=.34)),
'zombie8':dict(sex='female',race={'african':.4,'caucasian':.6},old=.3,browsoft=.5,build={(av,'max'):.6,(av,av):.4},face={**slack,'head/head-round':.4},clothes='female_casualsuit02',shirt='7a6f5c',shoes='shoes06',hair='ponytail01',haircolor='2a1d16',brow='eyebrow009',skin='middleage_african_female',zombie=Zb(1,(1.02,1.05,.95),('run',0,.56,.28,.36,1,WET,.45),('gut',.01,.64,.24,.18,1),('run',0,.73,.14,.18,1,WET,.0),sat=.5,pale=.34)),
'beto':dict(sex='male',race={'caucasian':1},old=.18,build={(av,av):.8,(av,'max'):.2},face={'head/head-oval':.5,'nose/nose-scale-horiz-incr':.3},clothes='male_casualsuit03',shirt='8a5a4a',shoes='shoes01',hair='short02',haircolor='4a3220',brow='eyebrow001',skin='young_caucasian_male2'),
'carlos':dict(sex='male',race={'caucasian':.8,'african':.2},old=.35,build={('min','max'):.75,(av,'max'):.25},face={'head/head-round':.7,'head/head-fat-incr':.6,'nose/nose-volume-incr':.5},clothes='male_worksuit01',shoes='shoes04',hair='short01',haircolor='2b211b',brow='eyebrow002',skin='middleage_caucasian_male',skintint=(.93,.88,.84)),
'davi':dict(sex='male',race={'african':1},old=0,build={('min','min'):.55,(av,av):.45},face={'head/head-oval':.4},clothes='male_casualsuit06',shirt='c9b26a',shoes='shoes05',hair='afro01',haircolor='1d1714',brow='eyebrow003',skin='young_african_male'),
'nelson':dict(sex='male',race={'caucasian':1},old=.72,build={('min',av):.6,('min','max'):.4},face={'nose/nose-scale-vert-incr':.4,'nose/nose-hump-incr':.5},clothes='male_casualsuit05',shoes='shoes04',hair='short01',haircolor='9a958c',browcolor='8a857c',brow='eyebrow004',skin='old_caucasian_male'),
'kenji':dict(sex='male',race={'asian':1},old=.12,build={('min',av):.6,('min','min'):.4},face={'head/head-round':.3},clothes='male_elegantsuit01',shoes='shoes04',hair='short02',haircolor='1c1918',brow='eyebrow005',skin='young_asian_male'),
'leo':dict(sex='male',race={'caucasian':.6,'asian':.4},old=0,build={('min','min'):.35,(av,av):.65},face={'head/head-triangular':.3,'nose/nose-scale-horiz-decr':.3},clothes='male_casualsuit02',shirt='4b5563',shoes='shoes06',hair='short03',haircolor='5b3a22',brow='eyebrow006',skin='young_caucasian_male'),
'ana':dict(sex='female',race={'caucasian':1},old=0,browsoft=.55,build={('min',av):.8,(av,av):.2},face={**soft,'head/head-oval':.7},clothes='female_casualsuit01',shirt='5d7a5a',shoes='shoes05',hair='ponytail01',haircolor='6a4528',brow='eyebrow009',skin='young_caucasian_female'),
'rosa':dict(sex='female',race={'african':.7,'caucasian':.3},old=.35,browsoft=.6,build={(av,'max'):.7,(av,av):.3},face={'head/head-round':.5,'head/head-fat-incr':.3},clothes='female_casualsuit01',shirt='a8503c',shoes='shoes04',hair='bob02',haircolor='231a17',brow='eyebrow009',skin='middleage_african_female',skintint=(1.12,1.1,1.05)),
'yumi':dict(sex='female',race={'asian':1},old=.05,browsoft=.6,build={('min','min'):.5,('min',av):.5},face={**soft,'head/head-round':.4},clothes='female_casualsuit02',shirt='6d5a86',shoes='shoes06',hair='long01',hairlength=.2,haircolor='1d1917',brow='eyebrow009',skin='young_asian_female'),
'marta':dict(sex='female',race={'caucasian':1},old=.7,browsoft=.5,build={('min',av):.5,('min','max'):.5},face={'head/head-round':.4,'nose/nose-volume-incr':.3},clothes='male_casualsuit05',shoes='shoes01',hair='bob02',haircolor='a7a29a',browcolor='8a857c',brow='eyebrow009',skin='old_caucasian_female'),
'carla':dict(sex='female',race={'caucasian':.7,'african':.3},old=.25,browsoft=.6,build={('min','max'):.6,(av,'max'):.4},face={**soft,'head/head-round':.6,'head/head-fat-incr':.4},clothes='male_worksuit01',shoes='shoes02',hair='ponytail01',haircolor='2d1f18',brow='eyebrow009',skin='middleage_caucasian_female',skintint=(.92,.85,.79)),
'bia':dict(sex='female',race={'african':1},old=0,browsoft=.6,build={(av,'min'):.5,(av,av):.5},face={**soft,'head/head-oval':.5},clothes='male_casualsuit03',shirt='4f6f78',shoes='shoes05',hair='afro01',haircolor='241a16',brow='eyebrow009',skin='young_african_female'),
}
def write(path,parts,joints,png=None):
    data=b'';views=[];acc=[];prims=[];mats=[]
    def put(a,t,c,**k):
        nonlocal data; x=a.tobytes(); views.append(dict(buffer=0,byteOffset=len(data),byteLength=len(x))); data+=x+b'\0'*(-len(x)%4); acc.append(dict(bufferView=len(views)-1,componentType=t,type=c,count=len(a),**k)); return len(acc)-1
    names=[b for b in BONES if b in joints]+['neck']; idx={BONES.index(b):names.index(b) for b in names if b in BONES}
    for p in parts:
        o=np.argsort(-p['B'],1)[:,:4]; w=np.take_along_axis(p['B'],o,1); w/=w.sum(1,keepdims=True); jn=np.vectorize(lambda q:idx.get(q,0))(o); P=p['P'].astype('<f4')
        at=dict(POSITION=put(P,5126,'VEC3',min=P.min(0).tolist(),max=P.max(0).tolist()),NORMAL=put(p['N'].astype('<f4'),5126,'VEC3'),TEXCOORD_0=put(p['UV'].astype('<f4'),5126,'VEC2'),JOINTS_0=put(jn.astype('<u2'),5123,'VEC4'),WEIGHTS_0=put(w.astype('<f4'),5126,'VEC4'))
        prims.append(dict(attributes=at,indices=put(p['I'].astype('<u2'),5123,'SCALAR'),material=len(mats))); pb={} if png is not None else dict(baseColorFactor=p['color']); 
        if png is not None: pb['baseColorTexture']=dict(index=0)
        mats.append(dict(name=p['name'],pbrMetallicRoughness=pb))
    ib=np.tile(np.eye(4),(len(names),1,1)); ib[:,3,:3]=[-joints[b] for b in names]; ibm=put(ib.astype('<f4').reshape(-1,16),5126,'MAT4'); n=len(names)
    j=dict(asset=dict(version='2.0'),scene=0,scenes=[dict(nodes=list(range(n+1)))],nodes=[dict(name=b,translation=[float(q) for q in joints[b]]) for b in names]+[dict(name='body',mesh=0,skin=0)],skins=[dict(joints=list(range(n)),inverseBindMatrices=ibm)],meshes=[dict(primitives=prims)],materials=mats,accessors=acc,bufferViews=views)
    if png is not None:
        b=io.BytesIO(); png.convert('RGB').quantize(256,Image.Quantize.MEDIANCUT,kmeans=12,dither=Image.Dither.FLOYDSTEINBERG).save(b,'PNG',optimize=True); b=b.getvalue(); views.append(dict(buffer=0,byteOffset=len(data),byteLength=len(b))); data+=b+b'\0'*(-len(b)%4); j.update(textures=[dict(source=0)],images=[dict(bufferView=len(views)-1,mimeType='image/png')])
    j['buffers']=[dict(byteLength=len(data))]; t=json.dumps(j).encode(); t+=b' '*(-len(t)%4)
    open(path,'wb').write(struct.pack('<4sII',b'glTF',2,28+len(t)+len(data))+struct.pack('<I4s',len(t),b'JSON')+t+struct.pack('<I4s',len(data),b'BIN\0')+data)
def finish(name,look):
    person(name,look)
    with open(OUT+name+'.log','w') as log: subprocess.run([sys.argv[2],'-b','--factory-startup','--python-exit-code','1','-P',HERE+'/reduzir.py','--',name],stdout=log,stderr=log,check=True)
    q=np.load(OUT+name+'_low.npz'); z=np.load(OUT+name+'.npz'); t=np.load(OUT+name+'_tex.npy')[::-1]
    write(HERE+f'/../assets/{name}.glb',[dict(name='outfit',color=[1,1,1,1],P=q['P'],N=q['N'],UV=q['UV'],B=q['W'],I=q['I'])],{str(k):v*.1 for k,v in zip(z['jn'],z['jv'])},Image.fromarray((np.clip(t,0,1)*255).astype(np.uint8)))
    print(name,len(q['P']),'vertices',len(q['I'])//3,'triangles',flush=True)
if __name__=='__main__':
    from multiprocessing import Pool
    with Pool(4) as p: p.starmap(finish,[(k,v) for k,v in G.items() if len(sys.argv)<4 or k in sys.argv[3:]])
