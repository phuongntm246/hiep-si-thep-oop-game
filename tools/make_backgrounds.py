#!/usr/bin/env python3
"""Builds the painted battle-backdrop layers of the game (assets/art/backdrops/), reproducibly.

Usage: python tools/make_backgrounds.py [out_dir]       (default: assets/art/backdrops of this repository)
Needs: numpy, opencv-python, Pillow. Inputs: tools/backdrop_sources/*.jpg, free Pollinations.ai plates
(image.pollinations.ai, model Sana, 1024x448); the exact prompts and seeds are in tools/backdrop_sources/prompts.json.
The design notes and approved mockups live outside the repository in "OOP Game Designs/backgrounds/design.md".

Post-processing (same output on every run): watermark inpaint, floor line moved to y~338 with a painted stone floor,
gradient map onto the art-bible palette, Kuwahara brush strokes, torches/banners/light shafts/lava cracks, depth blur,
calm dark band behind the hand, vignette, canvas grain. The foreground arches and the fog are fully procedural.

Writes, per mood (normal, elite, boss, boss_p2):
  bg_<mood>_far.jpg  1344x756 opaque plate (5% overscan for parallax), JPEG q92 4:4:4 (raylib built with JPG support)
  bg_<mood>_mid.png  1408x792 RGBA foreground arch; fully transparent pixels get flat colour so the PNG stays small
and bg_fog.png, a 1024x160 grey+alpha fog band that tiles horizontally (the game tints it per mood).
Layout constants follow the game's 1280x720 virtual screen: floor line ~y338, feet y364, hand cards y500+.
"""
import os, sys
import numpy as np, cv2
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "backdrop_sources")
OUT = os.path.join(HERE, "..", "assets", "art", "backdrops")
FW, FH = 1344, 756
OX, OY = (FW - 1280) // 2, (FH - 720) // 2
MW, MH = 1408, 792
MOX, MOY = (MW - 1280) // 2, (MH - 720) // 2

def hexc(h): h=h.lstrip('#'); return np.array([int(h[i:i+2],16) for i in (0,2,4)],np.float32)/255


def smooth(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)


def fft_noise(h, w, beta=2.0, seed=0, aniso=(1.0,1.0)):
    r = np.random.default_rng(seed)
    fy = np.fft.fftfreq(h)[:,None]*aniso[0]; fx = np.fft.rfftfreq(w)[None,:]*aniso[1]
    f = np.sqrt(fx**2+fy**2); f[0,0]=1
    spec = (r.normal(size=f.shape)+1j*r.normal(size=f.shape))/f**(beta/2)
    spec[0,0]=0
    n = np.fft.irfft2(spec, s=(h,w))
    n = (n-n.min())/(n.max()-n.min()); return n.astype(np.float32)


def kuwahara(img, r=4):
    # img float32 HxWx3 0..1 ; classic 4-quadrant Kuwahara via box filters
    img=img.astype(np.float32); lum=img.mean(2)
    k=r+1
    means=[];vars_=[]
    for dy,dx in ((-r,-r),(-r,0),(0,-r),(0,0)):
        M=np.float32([[1,0,dx+r/2],[0,1,dy+r/2]])
        def box(a):
            b=cv2.blur(a,(k,k),borderType=cv2.BORDER_REFLECT)
            return cv2.warpAffine(b,np.float32([[1,0,-(dx+r/2)],[0,1,-(dy+r/2)]]),(a.shape[1],a.shape[0]),borderMode=cv2.BORDER_REFLECT)
        m=box(img); ml=box(lum); ml2=box(lum*lum)
        means.append(m); vars_.append(ml2-ml*ml)
    V=np.stack(vars_,0); idx=V.argmin(0)
    out=np.zeros_like(img)
    for i in range(4): out[idx==i]=means[i][idx==i]
    return out


def toimg(a): return Image.fromarray((np.clip(a,0,1)*255+0.5).astype(np.uint8))


def clean_plate(path, masks=()):
    a=cv2.imread(path); h,w=a.shape[:2]
    m=np.zeros((h,w),np.uint8); m[h-36:h-4, w-150:w-4]=255; m[h-30:h-4, 0:110]=255
    for (x0,y0,x1,y1) in masks: m[y0:y1,x0:x1]=255
    a=cv2.inpaint(a,m,11,cv2.INPAINT_TELEA)
    g=a.mean(2); rows=np.where(g.mean(1)>10)[0]; cols=np.where(g.mean(0)>10)[0]
    a=a[rows[0]:rows[-1]+1, cols[0]:cols[-1]+1][3:-3,3:-3]
    return a[:,:,::-1].astype(np.float32)/255


def ramp(stops):
    # stops: list of (pos, hex)
    xs=np.array([s[0] for s in stops]); cs=np.array([hexc(s[1]) for s in stops])
    lut=np.stack([np.interp(np.linspace(0,1,256),xs,cs[:,i]) for i in range(3)],1)
    return lut.astype(np.float32)

RAMPS = {
    "normal": ramp([(0,"#0b0911"),(0.18,"#16121e"),(0.35,"#231d31"),(0.55,"#383149"),(0.75,"#5a5168"),(0.9,"#9a8a8a"),(1,"#e8c9a0")]),
    "elite":  ramp([(0,"#0a0b14"),(0.2,"#141626"),(0.4,"#212842"),(0.6,"#34405f"),(0.8,"#6a78a4"),(1,"#c8d2f0")]),
    "boss":   ramp([(0,"#0b0710"),(0.2,"#17111f"),(0.4,"#2a1b3c"),(0.6,"#45285f"),(0.8,"#7a4fa0"),(1,"#d6b0ff")]),
    "boss2":  ramp([(0,"#0e0507"),(0.2,"#1e0a0e"),(0.4,"#3a1016"),(0.6,"#6a1a22"),(0.8,"#b8402e"),(1,"#ffb070")]),
}

def gradmap(img, lut, keep=0.25):
    lum=(img@np.array([0.3,0.59,0.11],np.float32))
    lum=np.clip(lum,0,1)
    mapped=lut[(lum*255).astype(np.int32)]
    # keep some original chroma
    chroma=img-lum[...,None]
    return np.clip(mapped+keep*chroma,0,1)


def stroke_tex(H,W,seed=1,length=41,angle=0):
    n=np.random.default_rng(seed).random((H,W)).astype(np.float32)
    n=cv2.GaussianBlur(n,(0,0),1.2)
    k=np.zeros((length,length),np.float32); k[length//2,:]=1; k/=k.sum()
    if angle:
        M=cv2.getRotationMatrix2D((length/2,length/2),angle,1); k=cv2.warpAffine(k,M,(length,length)); k/=k.sum()
    s=cv2.filter2D(n,-1,k,borderType=cv2.BORDER_REFLECT)
    s=(s-s.mean())/s.std()
    return s


def floor_plane(W=FW,H=FH, y0=348, yv=170, cx=None, seed=4, mortar_k=0.18):
    cx = W/2 if cx is None else cx
    yy,xx=np.mgrid[0:H,0:W].astype(np.float32)
    dy=np.maximum(yy-yv,1.0); z=260.0/dy
    v=z*3.2; row=np.floor(v)
    hr=np.sin(row*91.7)*1e4; hr=hr-np.floor(hr)
    widths=1.0+0.8*hr
    u=(xx-cx)*z/60.0/widths*0.7 + hr*7.3
    col=np.floor(u); fu=u-col; fv=v-row
    hsh=np.sin(col*12.9898+row*78.233)*43758.5453; rnd=hsh-np.floor(hsh)
    aa=np.clip(z*0.04,0.02,0.3)
    edge=np.minimum(np.minimum(fu,1-fu)*widths, np.minimum(fv,1-fv)*0.6)
    mortar=1-smooth(0.0,0.03+aa,edge)
    n=fft_noise(H,W,beta=2.4,seed=seed)
    st=stroke_tex(H,W,seed=seed+1,length=45)
    stone=0.62+0.08*rnd+0.28*(n-0.5)+0.05*st
    val=stone*(1-mortar_k*mortar)
    val=np.where(yy<y0,0,val)
    return val.astype(np.float32), z


def dof_blur(img, y_focus, y_end, max_sigma=3.0):
    # blur rows below the focus plane progressively (stack of 4 blur levels)
    levels=[img]+[cv2.GaussianBlur(img,(0,0),max_sigma*k/3) for k in (1,2,3)]
    y=np.arange(img.shape[0],dtype=np.float32)[:,None,None]
    t=np.clip((y-y_focus)/(y_end-y_focus),0,1)*3
    out=np.zeros_like(img)
    for i in range(3):
        w=np.clip(1-np.abs(t-i),0,1); out+=w*levels[i]
    out+=np.clip(t-2,0,1)*levels[3]*(t>2)
    # renormalise weights
    wsum=sum(np.clip(1-np.abs(t-i),0,1) for i in range(3))+np.clip(t-2,0,1)*(t>2)
    return out/np.maximum(wsum,1e-6)


def build_far_arr(src, src_floor, src_cut=None, dst_floor=338, floor_gain=1.0, pool=(0.0,"#8090c0"), kuw=3,
              grade=None, grade_mix=0.5, sat=0.8, gain=1.0, gamma=1.0, vanish_x=640, floor_seed=4, seam=60, fcol=None, top_fill=None, scale=None, post=None):
    h,w=src.shape[:2]
    if src_cut: src=src[:src_cut]
    s=(FW/w) if scale is None else scale
    sc=cv2.resize(src,(round(w*s),round(src.shape[0]*s)),interpolation=cv2.INTER_CUBIC)
    if sc.shape[1]<FW:
        padl=(FW-sc.shape[1])//2; padr=FW-sc.shape[1]-padl
        sc=cv2.copyMakeBorder(sc,0,0,padl,padr,cv2.BORDER_REFLECT)
        edge=np.ones(FW,np.float32); edge[:padl]=np.linspace(0.35,1,padl); edge[FW-padr:]=np.linspace(1,0.35,padr)
        sc=sc*edge[None,:,None]
    shift=round(src_floor*s-(dst_floor+OY))
    canvas=np.zeros((FH,FW,3),np.float32)
    if top_fill is not None: canvas[:]=top_fill
    seg=sc[max(shift,0):]
    y0=max(-shift,0); n=min(seg.shape[0],FH-y0); canvas[y0:y0+n]=seg[:n]
    if y0>0: canvas[:y0]=sc[0:1]*np.linspace(0.6,1,y0)[:,None,None]
    filled=y0+n
    fl,z=floor_plane(y0=dst_floor+OY, yv=dst_floor+OY-170, cx=vanish_x+OX, seed=floor_seed)
    if fcol is None:
        band=canvas[max(filled-40,0):filled-6]; fcol=np.median(band.reshape(-1,3),0)
    else: fcol=hexc(fcol)
    yy,xx=np.mgrid[0:FH,0:FW].astype(np.float32)
    fade=1-0.8*smooth(filled-30,filled+260,yy)
    poolg=np.exp(-(((xx-(vanish_x+OX))/520)**2+((yy-filled)/150)**2))
    floorimg=fl[...,None]*(fcol*1.5*floor_gain*fade[...,None] + hexc(pool[1])*pool[0]*poolg[...,None])
    blend=smooth(filled-seam,filled-4,yy)[...,None] if filled<FH else np.zeros((FH,1,1),np.float32)
    canvas=canvas*(1-blend)+floorimg*blend
    if post is not None: canvas=post(canvas)
    img=np.clip(canvas,0,1)**gamma*gain
    lum=img@np.array([0.3,0.59,0.11],np.float32)
    img=lum[...,None]+(img-lum[...,None])*sat
    if grade is not None:
        img=img*(1-grade_mix)+gradmap(np.clip(img,0,1),RAMPS[grade],0.6)*grade_mix
    img=kuwahara(np.clip(img,0,1),kuw)
    return np.clip(img,0,1), filled


def shafts(H,W, origin, angle_deg, spread_deg, count, length, col, amt, seed=3):
    # soft additive light beams fanning out from origin (far-layer coords)
    yy,xx=np.mgrid[0:H,0:W].astype(np.float32)
    dx=xx-origin[0]; dy=yy-origin[1]
    ang=np.degrees(np.arctan2(dy,dx)); dist=np.sqrt(dx*dx+dy*dy)
    r=np.random.default_rng(seed); acc=np.zeros((H,W),np.float32)
    for i in range(count):
        a=angle_deg+r.uniform(-spread_deg,spread_deg); wdt=r.uniform(1.0,3.2); s=r.uniform(0.5,1.0)
        acc+=s*np.exp(-((ang-a)/wdt)**2)
    fall=np.exp(-dist/length)*smooth(0,60,dist)
    acc=acc*fall
    acc=cv2.GaussianBlur(acc,(0,0),6)
    return acc[...,None]*hexc(col)*amt


def glow(H,W,x,y,r,col,amt,squash=1.0):
    yy,xx=np.mgrid[0:H,0:W].astype(np.float32)
    g=np.exp(-(((xx-x)**2)+((yy-y)/squash)**2)/(2*(r/2.2)**2))
    return g[...,None]*hexc(col)*amt


def torch(img, x, y, scale=1.0, amt=1.0, magic=None):
    X=x+OX; Y=y+OY; H,W=img.shape[:2]
    hot = magic or "#f2a65a"
    out=img+glow(H,W,X,Y-10*scale,190*scale,hot,0.20*amt)+glow(H,W,X,Y-10*scale,70*scale,hot,0.22*amt)
    yy,xx=np.mgrid[0:H,0:W].astype(np.float32)
    # iron bracket: arm into the wall + cup
    arm=(np.abs(xx-X)<2.2*scale)&(yy>Y+2*scale)&(yy<Y+20*scale)
    cup=(np.abs(xx-X)<(7.5*scale-(yy-Y)*0.45))&(yy>Y-1*scale)&(yy<Y+6*scale)
    ring=(np.abs(yy-(Y+20*scale))<2*scale)&(np.abs(xx-X)<5*scale)
    iron=(arm|cup|ring).astype(np.float32); iron=cv2.GaussianBlur(iron,(0,0),0.7)[...,None]
    out=out*(1-iron)+hexc("#16111b")*iron
    # flame: teardrop pointing up, outer orange, core pale
    t=(Y-yy)/(26*scale)            # 0 at base, 1 at tip
    halfw=6.5*scale*np.clip(np.maximum(np.sin(np.clip(t,0,1)*np.pi),0)**0.6*(1-t*0.55),0,1)
    halfw=np.where((t>=0)&(t<=1),halfw,0)
    d=np.abs(xx-X-1.5*scale*np.sin(t*3))/np.maximum(halfw,1e-3)
    outer=np.clip(1-d,0,1)*((t>=-0.05)&(t<=1))
    outer=cv2.GaussianBlur(outer.astype(np.float32),(0,0),0.9*scale)
    core=cv2.GaussianBlur((np.clip(1-d*1.6,0,1)*(t<0.6)).astype(np.float32),(0,0),0.9*scale)
    ocol=hexc("#f2a65a") if magic is None else hexc(magic)
    ccol=hexc("#ffdfbd") if magic is None else np.clip(hexc(magic)*0.5+0.6,0,1)
    out=out*(1-outer[...,None])+ocol*1.1*outer[...,None]
    out=out*(1-core[...,None])+ccol*core[...,None]
    return out


def banner(img, x, top, w, h, col="#6e1f2b", trim="#c1995a", seed=1, light=0.0):
    H,W=img.shape[:2]; X=x+OX; T=top+OY
    yy,xx=np.mgrid[0:H,0:W].astype(np.float32)
    r=np.random.default_rng(seed)
    # tattered bottom edge: noisy, with a V cut
    bx=(xx-X)/(w/2)
    bottom=T+h - np.abs(bx)*(-0.12*h) - 0.22*h*(1-np.abs(bx)) 
    rag=fft_noise(H,W,beta=1.6,seed=seed)[...,]; bottom=bottom+ (rag-0.5)*0.18*h
    sway=np.sin((yy-T)/h*2.0)*3
    inside=(np.abs(xx-X-sway)<w/2)&(yy>T)&(yy<bottom)
    a=cv2.GaussianBlur(inside.astype(np.float32),(0,0),0.8)
    # cloth shading: vertical folds
    folds=0.75+0.25*np.sin((xx-X)/w*np.pi*3.0+0.5)
    shade=folds*(1-0.45*smooth(T,T+h,yy))
    c=hexc(col)*shade[...,None]*(1.0+light)
    # gold trim near edges and a pole
    edge=(np.abs(np.abs(xx-X-sway)-w/2+3)<2)&inside
    c=np.where(edge[...,None], hexc(trim)*0.55*shade[...,None], c)
    pole=(np.abs(yy-T)<3)&(np.abs(xx-X)<w/2+8)
    c=np.where(pole[...,None], hexc("#2a2026"), c); a=np.maximum(a,pole.astype(np.float32))
    return img*(1-a[...,None])+c*a[...,None]


def canvas_grain(h,w,seed=1):
    n=fft_noise(h,w,beta=1.2,seed=seed); return (n-0.5)


def readability(img, mood, top=0.55, band=0.8):
    H,W=img.shape[:2]; y=(np.arange(H,dtype=np.float32)-OY)[:,None,None]
    out=img
    # calm band behind the hand: y 440 -> 720 fades to abyss
    abyss=hexc("#0e0b14") if mood!="boss2" else hexc("#120607")
    t=smooth(420,640,y)*band
    out=out*(1-t)+abyss*t
    # top shade under the HUD bar
    t2=(1-smooth(30,170,y))*top
    out=out*(1-t2)+abyss*t2
    # side vignette
    x=(np.arange(W,dtype=np.float32)-OX)[None,:,None]
    v=np.clip(np.maximum(1-smooth(-40,260,x), smooth(1020,1320,x)),0,1)*0.55
    out=out*(1-v)+abyss*v
    return np.clip(out,0,1)


def finish(img, seed=1):
    g=canvas_grain(img.shape[0],img.shape[1],seed)[...,None]
    return np.clip(img+g*0.035,0,1)


def cool_shadows(img, strength=0.35, col="#241f2e"):
    lum=img@np.array([0.3,0.59,0.11],np.float32)
    w=(1-smooth(0.05,0.35,lum))[...,None]*strength
    tint=hexc(col)/max(hexc(col).max(),1e-3)  # hue of the navy-purple
    return img*(1-w)+ (lum[...,None]*tint*1.15)*w


def crop720(img,dx=0,dy=0): return img[OY+dy:OY+dy+720, OX+dx:OX+dx+1280]


def mid_frame(mood, seed=2, pillar_w=78, apex=6, spring=230, pointed=False):
    yy,xx=np.mgrid[0:MH,0:MW].astype(np.float32)
    X=xx-MOX; Y=yy-MOY
    cx=640; a=640-pillar_w
    t=np.clip((X-cx)/a,-1,1)
    if pointed:
        R=2*a*0.85; xc=np.where(X<cx, 1280-pillar_w-(2*a-R), pillar_w+(2*a-R))
        s_=np.sqrt(np.clip(R*R-(X-xc)**2,0,None)); s0=np.sqrt(R*R-(cx-np.where(cx<cx+1,1280-pillar_w-(2*a-R),0))**2)
        shape=np.clip(s_/s0,0,1)
    else: shape=np.sqrt(np.clip(1-t*t,0,1))
    curve=spring-(spring-apex)*shape
    dA=curve-Y; dL=pillar_w-X; dR=X-(1280-pillar_w)
    d=np.maximum.reduce([dA,dL,dR])
    alpha=smooth(-1.2,1.2,d)
    n=fft_noise(MH,MW,beta=2.2,seed=seed); n2=fft_noise(MH,MW,beta=1.4,seed=seed+5)
    st=stroke_tex(MH,MW,seed=seed+9,length=25,angle=70)
    base=hexc("#100c16")
    col=base*(0.75+0.55*n[...,None])+(n2[...,None]-0.5)*0.03+st[...,None]*0.006
    ang=np.arctan2(Y-(spring+40),X-cx)
    joints_arch=np.abs(np.sin(ang*21))<0.03
    blocks=(np.abs(((Y+MOY)%74)-37)>35.5)|((np.abs(((X+ (np.floor((Y+MOY)/74)%2)*20)%40)-20)>19.2)&False)
    is_arch=(dA>=np.maximum(dL,dR))
    joint=np.where(is_arch,joints_arch,blocks)&(d>5)
    col=np.where(joint[...,None],col*0.5,col)
    rim=np.exp(-np.clip(d,0,None)/2.5)*(d>-1)
    warm=hexc("#f2a65a"); cool=hexc("#514c61")
    side=np.clip((X-cx)/640*0.5+0.5,0,1)[...,None]
    rimcol=warm*(1-side)*0.65+cool*side*1.1
    if mood=="boss2": rimcol=hexc("#ff5a3c")*0.75
    elif mood=="boss": rimcol=warm*(1-side)*0.4+hexc("#7a4fa0")*(0.4+0.5*side)
    elif mood=="elite": rimcol=warm*(1-side)*0.5+hexc("#6a78a4")*(0.3+0.6*side)
    col=col+rim[...,None]*rimcol*0.55
    col=col+np.exp(-np.clip(d,0,None)/30.0)[...,None]*rimcol*0.09
    if mood in ("boss","boss2"):
        # glowing rune strip carved down each pillar's inner face
        rc=hexc("#b07aff") if mood=="boss" else hexc("#ff5a3c")
        for px in (pillar_w-16, 1280-pillar_w+16):
            rr=np.sin(np.floor((Y-280)/14)*37.1)*1e4; rr=rr-np.floor(rr)
            strip=(np.abs(X-px)<1.4+1.2*(rr>0.7))&(Y>280)&(Y<470)&(rr>0.35)&(((Y-280)%14)<9)
            sg=cv2.GaussianBlur(strip.astype(np.float32),(0,0),1.0)
            halo=cv2.GaussianBlur(strip.astype(np.float32),(0,0),7.0)*3
            col=col+(sg[...,None]*rc*0.6+halo[...,None]*rc*0.14)*(d>3)[...,None]
    col=np.clip(col,0,1)
    return Image.fromarray((np.dstack([col,alpha])*255+0.5).astype(np.uint8),"RGBA")


def normal_far():
    src=clean_plate(SRC+"/normal_c606.jpg")
    hs,ws=src.shape[:2]; s=FW/ws; vx=515*s-OX
    n,filled=build_far_arr(src,src_floor=358,dst_floor=338,grade="normal",grade_mix=0.6,gain=1.0,gamma=1.12,sat=0.75,
                           vanish_x=vx,pool=(0.22,"#f2a65a"),floor_gain=0.52,kuw=2,seam=40)
    H,W=n.shape[:2]
    for (x,y,sc_) in ((118,225,1.35),(452,185,1.15),(828,185,1.15),(1162,225,1.35)):
        n=torch(n,x,y,sc_)
    n=n+glow(H,W,vx+OX,300+OY,140,"#7a4fa0",0.18)
    n=n+glow(H,W,240+OX,372+OY,420,"#f2a65a",0.10,squash=0.22)+glow(H,W,900+OX,372+OY,380,"#f2a65a",0.05,squash=0.22)
    n=kuwahara(np.clip(n,0,1),3)
    n=dof_blur(n,385+OY,560+OY,3.2)
    n=readability(n,"normal",band=0.84)
    return finish(n,seed=5)


def elite_far():
    src=clean_plate(SRC+"/elite_c505.jpg")
    hs,ws=src.shape[:2]; vx=495*FW/ws
    e,filled=build_far_arr(src,src_floor=352,dst_floor=336,grade="elite",grade_mix=0.4,gain=1.05,sat=0.85,
                       vanish_x=vx-OX,pool=(0.3,"#7f8fd0"),floor_gain=0.62,kuw=2,seam=50)
    H,W=e.shape[:2]
    e=e+shafts(H,W,(vx,150+OY),98,12,8,650,"#8e9cff",0.15,seed=5)
    e=banner(e,375,46,56,186,col="#5e1a25",seed=3,light=0.0)
    e=banner(e,1025,46,56,186,col="#5e1a25",seed=4,light=-0.1)
    e=torch(e,140,232,1.35)
    e=e+glow(H,W,240+OX,372+OY,380,"#f2a65a",0.10,squash=0.22)+glow(H,W,900+OX,372+OY,380,"#6a78ff",0.07,squash=0.22)
    e=kuwahara(np.clip(e,0,1),3)
    # calm the cracked floor right under the fighters (HP bars / names live at y 375-430)
    yy=np.arange(FH,dtype=np.float32)[:,None,None]
    calm=smooth(360+OY,380+OY,yy)*(1-smooth(450+OY,500+OY,yy))
    e=e*(1-calm*0.6)+cv2.GaussianBlur(e,(0,0),4)*calm*0.6
    e=e*(1-0.18*calm)
    e=dof_blur(e,390+OY,560+OY,3.2)
    e=readability(e,"elite",band=0.84)
    return finish(e,seed=7)


def boss_far(enraged=False):
    src=clean_plate(SRC+"/boss_c505.jpg"); hs,ws=src.shape[:2]
    if enraged:
        hsv=cv2.cvtColor((src*255).astype(np.uint8),cv2.COLOR_RGB2HSV).astype(np.float32)
        purple=(hsv[...,0]>115)&(hsv[...,0]<160)&(hsv[...,1]>60)
        hsv[...,0]=np.where(purple,(hsv[...,0]-130+178)%180,hsv[...,0])
        src=cv2.cvtColor(hsv.astype(np.uint8),cv2.COLOR_HSV2RGB).astype(np.float32)/255
    vx=(480-ws/2)+640
    b,filled=build_far_arr(src,src_floor=372,dst_floor=345,scale=1.0,grade=("boss2" if enraged else "boss"),grade_mix=(0.6 if enraged else 0.4),
                           gain=(1.0 if enraged else 1.1),sat=(0.7 if enraged else 0.95),
                           vanish_x=vx,pool=(0.25,"#ff5a3c") if enraged else (0.35,"#9a6ad0"),floor_gain=(0.45 if enraged else 0.6),kuw=2,seam=40,
                           fcol=("#2a1418" if enraged else None))
    H,W=b.shape[:2]
    b=b+glow(H,W,vx+OX,170+OY,620,"#8e1e2a" if enraged else "#7a4fa0",0.25 if enraged else 0.20,squash=0.8)
    b=torch(b,140,232,1.35)
    b=torch(b,1140,232,1.35,magic=("#ff5a3c" if enraged else "#b07aff"))
    b=b+glow(H,W,240+OX,372+OY,380,"#f2a65a",0.10,squash=0.22)
    b=b+glow(H,W,900+OX,372+OY,420,"#ff5a3c" if enraged else "#9a6ad0",0.10,squash=0.22)
    b=kuwahara(np.clip(b,0,1),3)
    b=dof_blur(b,390+OY,560+OY,3.2)
    if enraged:
        # molten cracks radiating from the throne base, kept in the empty centre (not under the HP bars)
        m_=np.zeros((H,W),np.float32); r=np.random.default_rng(11)
        ox_,oy_=vx+OX,368+OY
        for i in range(9):
            ang=np.pi/2+r.uniform(-1.25,1.25); x,y=ox_+r.uniform(-60,60),oy_
            for k in range(int(r.uniform(5,9))):
                ang+=r.uniform(-0.45,0.45); step=r.uniform(12,22)
                nx,ny=x+np.cos(ang)*step*1.6,y+abs(np.sin(ang))*step*0.55
                if not (380+OX<nx<900+OX): break
                cv2.line(m_,(int(x),int(y)),(int(nx),int(ny)),1.0,1 if ny<430+OY else 2,cv2.LINE_AA); x,y=nx,ny
        m_=cv2.GaussianBlur(m_,(0,0),0.7)
        halo=cv2.GaussianBlur(m_,(0,0),5)*2.5
        b=b+m_[...,None]*hexc("#ffb070")*0.75+halo[...,None]*hexc("#ff5a3c")*0.35
        emb=np.zeros((H,W),np.float32)
        for i in range(40):
            emb[int(r.uniform(60,FH*0.55)),int(r.uniform(0,W))]=r.uniform(0.5,1.0)
        b=b+np.clip(cv2.GaussianBlur(emb,(0,0),1.0)*9,0,1)[...,None]*hexc("#f2a65a")*0.8
    b=readability(np.clip(b,0,1),"boss2" if enraged else "boss",band=0.84)
    return finish(b,seed=3)

def make_fog(W=1024, H=160):
    """Tileable (horizontally) wispy fog band; white RGB, the engine tints it per mood."""
    yy, xx = np.mgrid[0:H, 0:W * 3].astype(np.float32)
    r = np.random.default_rng(21)
    a = np.zeros((H, W * 3), np.float32)
    for i in range(16):
        cx = r.uniform(0, W); cy = r.uniform(0.35, 0.72) * H; sx = r.uniform(80, 240); sy = r.uniform(8, 24); al = r.uniform(0.1, 0.28)
        for off in (0, W, 2 * W):
            a += al * np.exp(-(((xx - (cx + off)) / sx) ** 2 + ((yy - cy) / sy) ** 2))
    a = a[:, W:2 * W]
    tex = fft_noise(H * 2, W, beta=3.0, seed=5, aniso=(1.0, 0.4))[:H]
    a = a * (0.35 + 1.1 * tex)
    a = 0.5 * (1 - np.exp(-a * 1.6))
    return Image.fromarray((np.dstack([np.ones_like(a)] * 3 + [a]) * 255).astype(np.uint8), "RGBA")



def pack_alpha(img):
    """Fully transparent pixels: the colour of the nearest visible pixel within 2 px (no dark fringe under bilinear
    filtering), black further away, so the mostly empty arch layer compresses well. Visible pixels are untouched."""
    a = np.array(img)
    hidden = a[..., 3] == 0
    dist, labels = cv2.distanceTransformWithLabels(hidden.astype(np.uint8), cv2.DIST_L2, 3, labelType=cv2.DIST_LABEL_PIXEL)
    lut = np.zeros((labels.max() + 1, 3), np.uint8)
    lut[labels[~hidden]] = a[~hidden][:, :3]
    near = lut[labels]
    rgb = np.where((hidden & (dist <= 2.0))[..., None], near, a[..., :3])
    rgb[hidden & (dist > 2.0)] = 0
    return Image.fromarray(np.dstack([rgb, a[..., 3]]), "RGBA")


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else OUT
    os.makedirs(out, exist_ok=True)
    far = {"bg_normal": np.clip(cool_shadows(normal_far(), 0.55), 0, 1), "bg_elite": elite_far(),
           "bg_boss": boss_far(False), "bg_boss_p2": boss_far(True)}
    mids = {"bg_normal": mid_frame("normal"), "bg_elite": mid_frame("elite", pointed=True),
            "bg_boss": mid_frame("boss", pointed=True), "bg_boss_p2": mid_frame("boss2", pointed=True)}
    for name, img in far.items():
        toimg(img).save(os.path.join(out, name + "_far.jpg"), quality=92, subsampling=0, optimize=True)
        pack_alpha(mids[name]).save(os.path.join(out, name + "_mid.png"), optimize=True)
    make_fog().convert("LA").save(os.path.join(out, "bg_fog.png"), optimize=True)
    print("layers written to", os.path.abspath(out))


if __name__ == "__main__":
    main()
