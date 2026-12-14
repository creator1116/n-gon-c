#!/usr/bin/env python3
"""Liberation Sans' GPOS kerning pairs (the kern feature Chrome 153 applies through HarfBuzz), for tools/make_font_exact.py (turn 487).
kernpairs(ttf, chars) -> ({(a, b): font units}, unitsPerEm)"""
import sys
from fontTools.ttLib import TTFont
def kernpairs(path, chars):
    f=TTFont(path); cmap=f.getBestCmap(); upem=f['head'].unitsPerEm
    g2c={cmap[ord(c)]:c for c in chars if ord(c) in cmap}
    names=[cmap[ord(c)] for c in chars if ord(c) in cmap]
    out={}
    gpos=f['GPOS'].table
    feats=[fr.Feature for fr in gpos.FeatureList.FeatureRecord if fr.FeatureTag=='kern']
    lk=set(i for ft in feats for i in ft.LookupListIndex)
    for li in sorted(lk):
        L=gpos.LookupList.Lookup[li]
        for st in L.SubTable:
            if L.LookupType==9: st=st.ExtSubTable
            if st.LookupType!=2 if hasattr(st,'LookupType') else False: pass
            if st.Format==1:
                cov=st.Coverage.glyphs
                for gi,ps in zip(cov,st.PairSet):
                    if gi not in g2c: continue
                    for pv in ps.PairValueRecord:
                        if pv.SecondGlyph in g2c and pv.Value1 and getattr(pv.Value1,'XAdvance',0):
                            out.setdefault((g2c[gi],g2c[pv.SecondGlyph]),pv.Value1.XAdvance)
            else:
                cov=st.Coverage.glyphs; cd1=st.ClassDef1.classDefs; cd2=st.ClassDef2.classDefs
                for gi in cov:
                    if gi not in g2c: continue
                    c1=cd1.get(gi,0); rec=st.Class1Record[c1]
                    for g2,ch2 in g2c.items():
                        c2=cd2.get(g2,0); v=rec.Class2Record[c2].Value1
                        if v and getattr(v,'XAdvance',0): out.setdefault((g2c[gi],ch2),v.XAdvance)
    return out,upem
