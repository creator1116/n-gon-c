# The C's #info panels against tools/info_probe.py's shots (turn 491): python3 tools/info_compare.py 0 1 2 3 in the directory holding info_N.png.
# NGON_INFO_OPEN opens the details (bit k = panel k); NGON_UPDATES_FILE=<the API's JSON> stands in for api.github.com.
import os, sys, subprocess, numpy as np
from PIL import Image
W,H=1300,800
for w in sys.argv[1:]:
    w=int(w)
    if os.path.exists('shot_4.bmp'): os.remove('shot_4.bmp')
    env=dict(os.environ,NGON_WINDOW=f'{W}x{H}',NGON_AUTOPLAY='8',NGON_AUTOPLAY_SHOT='4',NGON_INFO_OPEN=str(1<<w),NGON_AP_EVENTS='2:move:5:5',NGON_RRLOG='/tmp/t491/rr.log')
    subprocess.run(['/home/claude/n-gon-c/ngon'],env=env,capture_output=True,timeout=120)
    c=np.array(Image.open('shot_4.bmp').convert('RGB')).astype(int); Image.fromarray(c.astype('uint8')).save(f'c_info_{w}.png')
    h=np.array(Image.open(f'info_{w}.png').convert('RGB')).astype(int)
    d=np.abs(c-h).max(2); reg=d[:, :840]
    print(w,'left 840 px: >4',int((reg>4).sum()),'max',int(reg.max()))
