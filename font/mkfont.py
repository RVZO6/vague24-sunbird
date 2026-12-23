#!/usr/bin/env python3
"""Builds VagueMono.ttc. Needs fonttools, and JetBrainsMono[wght].ttf from
https://github.com/google/fonts/tree/main/ofl/jetbrainsmono beside this file."""
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.transformPen import TransformPen
import glob, os
from fontTools.ttLib import TTCollection

os.chdir(os.path.dirname(os.path.abspath(__file__))); os.makedirs('out', exist_ok=True)
FAM='Vague Mono'; TRACK=-21  # -0.336px at 16px on a 1000 upm face
CALT=False  # the web theme's letter-spacing turns ligatures off
W={400:'Regular',500:'Medium',600:'SemiBold',700:'Bold',800:'ExtraBold'}
for wt,name in W.items():
    for it in (0,1):
        f=instantiateVariableFont(TTFont('JetBrainsMono[wght].ttf'),{'wght':wt}); gs=f.getGlyphSet(); hm=f['hmtx']
        if it:  # Chromium slants the upright face by 1/4
            new={}
            for g in f.getGlyphOrder():
                p=TTGlyphPen(None); 
                from fontTools.pens.recordingPen import DecomposingRecordingPen
                r=DecomposingRecordingPen(gs); gs[g].draw(r); r.replay(TransformPen(p,(1,0,.25,1,0,0))); new[g]=p.glyph()
            for g,v in new.items(): f['glyf'][g]=v
            for t in('fpgm','prep','cvt ','gasp'): 
                if t in f: del f[t]
        for g,(a,l) in list(hm.metrics.items()):
            if it: 
                gl=f['glyf'][g]; gl.recalcBounds(f['glyf']); l=getattr(gl,'xMin',0) or 0
            hm.metrics[g]=(a+TRACK*round(a/600) if a else 0,l)
        for t in('GSUB',):
            if not CALT and t in f:
                for r in f[t].table.FeatureList.FeatureRecord:
                    if r.FeatureTag in('calt','liga','clig'): r.Feature.LookupListIndex=[]; r.Feature.LookupCount=0
        n=f['name']; sty=(name if name!='Regular' or not it else '')+(' Italic' if it else ''); sty=sty.strip()
        for i in list(n.names):
            if i.nameID in(1,2,3,4,6,16,17,21,22,25): n.removeNames(nameID=i.nameID)
        rib={400:'Regular',700:'Bold'}
        for id_,s in {1:FAM,2:sty,3:f'{FAM} {sty} 1',4:f'{FAM} {sty}',6:f"VagueMono-{sty.replace(' ','')}"}.items(): n.setName(s.strip(),id_,3,1,0x409); n.setName(s.strip(),id_,1,0,0)
        o=f['OS/2']; o.usWeightClass=wt; o.xAvgCharWidth=600+TRACK; o.fsSelection=(o.fsSelection&~0x61)|(1 if it else 0)|(0x20 if wt==700 else 0)|(0x40 if wt==400 and not it else 0)
        f['head'].macStyle=(1 if wt==700 else 0)|(2 if it else 0); f['hhea'].advanceWidthMax=600+TRACK
        if it: f['post'].italicAngle=-14.0
        if 'STAT' in f: del f['STAT']
        if 'fvar' in f: del f['fvar']
        f.save(f"out/VagueMono-{sty.replace(' ','')}.ttf"); print(sty,o.usWeightClass)

c=TTCollection(); c.fonts=[TTFont(p) for p in sorted(glob.glob('out/*.ttf'))]; c.save('VagueMono.ttc')
