# Closed codes for the ring of n = 4, 5, 6 positions, exhaustive, first flip fixed to position 1. 'weak': the pair (last flip, first flip) is free; 'strong': it must be joined too.
# Run: python3 small_rings.py
import sys
def run(n):
    N=1<<n; out=[0,0]; ex=[None]
    seen=bytearray(N)
    def go(x,last,w):
        if len(w)==N-1:
            d=x
            if d and d&(d-1)==0:
                k=d.bit_length()-1
                if (k-last)%n in(1,n-1):
                    out[0]+=1
                    if (k-w[0])%n in(1,n-1): out[1]+=1
                    if ex[0] is None: ex[0]=w+[k]
            return
        for k in (((last+1)%n,(last-1)%n) if w else (0,)):
            y=x^(1<<k)
            if not seen[y]:
                seen[y]=1; go(y,k,w+[k]); seen[y]=0
    seen[0]=1; sys.setrecursionlimit(5000); go(0,None,[]); return out,ex[0]
for n in (4,5,6): 
    o,e=run(n); print(n,'closed words (first flip 0): weak',o[0],'of these strong',o[1],''.join(str(z+1) for z in e or []))
