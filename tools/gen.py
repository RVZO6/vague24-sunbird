#!/usr/bin/env python3
"""Builds vague24.theme.css from theme/.

head.css      header, frame colours and fonts
palette.json  the Vague palette
tokens.json   Discord's colour tokens as the web version of the theme resolves them
override.json tokens this theme sets differently
elements.css  layout
"""
import json, os

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "theme"))
w=n=json.load(open('tokens.json')); PAL=json.load(open('palette.json'))
inv={}
for k,v in PAL.items(): inv.setdefault(tuple(int(v[i:i+2],16) for i in(1,3,5)),k)
JUNK={(0,255,0),(0,0,255),(255,0,255),(255,255,0),(0,255,255),(255,0,0)}
OVERRIDE=json.load(open('override.json'))
lines=[];skipped=[]
for k in sorted(n):
    if k in OVERRIDE: lines.append(f'  --{k}: {OVERRIDE[k]};'); continue
    r,g,b,a=w[k]
    if (r,g,b) in JUNK: skipped.append(k); continue
    near=next((p for c,p in inv.items() if max(abs(c[0]-r),abs(c[1]-g),abs(c[2]-b))<=0),None)
    if a>=.999: v=f'#{int(r):02x}{int(g):02x}{int(b):02x}'
    else: v=f'rgba({int(r)}, {int(g)}, {int(b)}, {round(a,3):g})'
    lines.append(f'  --{k}: {v};'+(f' /* {near[6:]} */' if near and near!='vague-white' and a>=.999 else ''))
out=open('head.css').read().replace('@@TOKENS@@','\n'.join(lines)).replace('@@PALETTE@@','\n'.join(f'  --{k}: {v};' for k,v in PAL.items()))+open('elements.css').read()
open('../vague24.theme.css','w').write(out); print(len(lines),'tokens;',len(skipped),'skipped',len(out),'bytes')
