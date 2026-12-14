# turn 486: icon pixels, Chrome screenshot vs C shot, per class. Usage: python3 tools/orb_pixels.py orb.json chrome.png c_shot.bmp
import json, sys, numpy as np, collections
from PIL import Image
d=json.load(open(sys.argv[1])); H=np.array(Image.open(sys.argv[2]).convert('RGB')).astype(int); C=np.array(Image.open(sys.argv[3]).convert('RGB')).astype(int)
def snap(a,l): A=np.floor(a+0.5); return int(A), int(np.floor(a+l+0.5)-A)
st=collections.defaultdict(lambda:[0,0,0,0])
for card in d:
    for i in card['icons']:
        x,y,w,h=i['r']; X,W=snap(x,w); Y,Hh=snap(y,h)
        if Y<1 or Y+Hh+1>min(H.shape[0],C.shape[0]) or 'hover' in card['cls']: continue
        a=H[Y:Y+Hh,X:X+W]; b=C[Y:Y+Hh,X:X+W]; df=np.abs(a-b).max(2)
        k=i['cls'].split(' tooltip')[0].replace(' gun','').replace(' field','').replace(' tech','')
        if i['eop']<0.99*i['op']: k+=' (disabled)'
        s=st[k]; s[0]+=df.size; s[1]+=(df==0).sum(); s[2]+=(df<=1).sum(); s[3]+=(df<=4).sum()
T=[0,0,0,0]
for k,s in sorted(st.items()):
    print(f'{k:36s} px {s[0]:6d} exact {s[1]/s[0]*100:5.1f}% <=1 {s[2]/s[0]*100:5.1f}% <=4 {s[3]/s[0]*100:5.1f}%'); T=[a+b for a,b in zip(T,s)]
print(f'{"ALL":36s} px {T[0]:6d} exact {T[1]/T[0]*100:5.1f}% <=1 {T[2]/T[0]*100:5.1f}% <=4 {T[3]/T[0]*100:5.1f}%')
