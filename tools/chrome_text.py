"""Chrome 153 text on Linux, reproduced (turn 484): Liberation Sans unhinted, grayscale, subpixel x in 4 bins. The font size is Blink's font-cache key (size x 100 truncated, in float32), handed to FreeType in 26.6; outlines are FreeType's 26.6 points (implied midpoints by integer halving) rasterised by Skia's path scan converter; advances are FreeType's 16.16 linearHoriAdvance; the mask gamma is Skia's SkMaskGamma with Chrome's Linux SK_GAMMA_CONTRAST 0.2 and SK_GAMMA_EXPONENT 1.2.
Needs freetype-py and skia-python (tools only)."""
import numpy as np, freetype as F, skia
TTF={0:'/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf',1:'/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf',
     2:'/usr/share/fonts/truetype/liberation/LiberationSans-Italic.ttf',3:'/usr/share/fonts/truetype/liberation/LiberationSans-BoldItalic.ttf'}
def keysize(px): return float(np.floor(np.float32(np.float32(px)*np.float32(100))))/100
_faces={}
def face(style, px):
    k=(style,int(keysize(px)*64))
    if k not in _faces: f=F.Face(TTF[style]); f.set_char_size(k[1]); _faces[k]=f
    return _faces[k]
def glyph_path(f, ch):
    f.load_char(ch, F.FT_LOAD_NO_HINTING|F.FT_LOAD_NO_BITMAP)
    o=f.glyph.outline; pts=o.points; tags=o.tags; path=skia.Path(); start=0
    P=lambda p: skia.Point(p[0]/64, -p[1]/64)
    mid=lambda a,b: (int((a[0]+b[0])/2), int((a[1]+b[1])/2))
    for end in o.contours:
        cp=[(pts[i], tags[i]&1) for i in range(start,end+1)]; start=end+1
        if cp[0][1]: first=cp[0][0]; seq=cp[1:]
        elif cp[-1][1]: first=cp[-1][0]; seq=cp[:-1]
        else: first=mid(cp[0][0],cp[-1][0]); seq=cp
        path.moveTo(P(first)); ctrl=None
        for p,on in seq:
            if on:
                if ctrl is None: path.lineTo(P(p))
                else: path.quadTo(P(ctrl),P(p)); ctrl=None
            else:
                if ctrl is not None: path.quadTo(P(ctrl),P(mid(ctrl,p)))
                ctrl=p
        if ctrl is not None: path.quadTo(P(ctrl),P(first))
        path.close()
    return path, f.glyph.linearHoriAdvance/65536
def coverage(path, q, pad=8):
    """A8 coverage of the path at x offset q/4, origin at (pad + q/4, H - pad) in its own mask; returns (mask, ox, oy) with the origin pixel offsets"""
    b=path.getBounds(); x0=int(np.floor(b.left()))-2; y0=int(np.floor(b.top()))-2; w=int(np.ceil(b.right()))-x0+4; h=int(np.ceil(b.bottom()))-y0+4
    if w<=4 or h<=4 or b.isEmpty(): return None
    surf=skia.Surface(w,h); c=surf.getCanvas(); c.clear(skia.ColorTRANSPARENT); c.translate(-x0+q/4, -y0)
    c.drawPath(path, skia.Paint(AntiAlias=True, Color=skia.ColorBLACK))
    return surf.makeImageSnapshot().toarray()[:,:,3].astype(np.uint8), x0, y0
def scale255_3(i): return (i<<5)|(i<<2)|(i>>1)
def gamma_table(lum_i, contrast=0.2, g=1.2):
    src=np.float32(scale255_3(lum_i)/255.0); linSrc=np.float32(src**g); dst=np.float32(1-src); linDst=np.float32(dst**g)
    adj=np.float32(contrast*linDst)
    if abs(src-dst)<1/256: return np.arange(256,dtype=np.uint8)
    t=[]
    for i in range(256):
        a=np.float32(i/255.0); srca=np.float32(a+((1-a)*adj*a)); linOut=np.float32(linSrc*srca+(1-srca)*linDst)
        out=np.float32(linOut**np.float32(1/g)); t.append(int(np.floor(255*np.float32((out-dst)/(src-dst))+0.5)))
    return np.clip(np.array(t),0,255).astype(np.uint8)
def lum_index(rgb): r,g,b=rgb; return ((r*54+g*183+b*19)>>8)>>5
def bins(pen):
    xi=int(np.floor(pen)); q=int(np.floor((pen-xi+0.125)*4))
    if q==4: xi+=1; q=0
    return xi,q
