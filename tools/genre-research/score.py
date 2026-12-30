# Counts, for each loop in src/Sketch.h, how many tracks contain a loop, in any rotation, as consecutive chords (sus chords match any quality on that root)
# Run: python3 score.py Hooktheory.json.gz
import os
from analyse import *
import re
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../src/Sketch.h')).read()
def m(a,b): return a==b or (a.endswith('~') and re.match(r'\d+',b)[0]==a[:-1])
def has(q,l):
    # needs the chords in order and coming round again, or the whole loop once if the section holds just that
    L=len(l)
    for r in range(L):
        for i in range(len(q)-L+1):
            if all(m(q[i+j],l[(r+j)%L]) for j in range(L)): return True
    return False
for g,sel in T.items():
    S=list(sections(sel)); row=re.search(r'\{ "'+re.escape(g)+r'",.*',src)[0]; lp=re.findall(r'"([^"]*)"',row)[2:4]
    for f,mn in ((0,False),(1,True)):
        n=len({x[:2] for x in S if x[2]==mn}); print(f'\n{g} {"minor" if mn else "major"} ({n} tracks)')
        cur=[l.strip() for l in lp[f].split(',')]
        # candidates: every closed 2-4 chord run
        cand=collections.defaultdict(set)
        for a,s,mm,q,*_ in S:
            if mm!=mn: continue
            q2=q
            for L in (2,3,4):
                for i in range(len(q2)-L+1):
                    w=tuple(q2[i:i+L])
                    if len(set(w))==L and not any('~' in c for c in w) and (L==2 and i+2<len(q2) and q2[i+2]==w[0] or L>2 and (i+L==len(q2) or q2[i+L]==w[0])): cand[canon(w)].add((a,s))
        print('  current:',', '.join(f'[{l}]={len({x[:2] for x in S if x[2]==mn and has(x[3],l.split())})}' for l in cur))
        for L in (2,3,4):
            c=[(k,v) for k,v in cand.items() if len(k)==L]; c.sort(key=lambda z:-len(z[1]))
            print(f'  closed {L}:',', '.join(f'[{" ".join(k)}]={len(v)}' for k,v in c[:9] if len(v)>1 or n<12))
