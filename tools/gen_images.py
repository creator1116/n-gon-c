#!/usr/bin/env python3
"""Regenerate src/images_gen.c from assets/images/*.png (the images n-gon loads by URL, turn 435).
Run from the repo root: python3 tools/gen_images.py"""
import os
names=['Hotpot6.png','Hotpot-removed.png','MOSHED-2023-4-20-12-55-58-removebg-preview.png']
out=['/* images_gen.c: the PNG files n-gon loads from raw.githubusercontent.com/Whyisthisnotavalable/image-yy/main/ (turn 435),',
' * built in as the bytes of assets/images/<name>. Generated: tools/gen_images.py. */','#include "image.h"']
tab=[]
for i,n in enumerate(names):
    d=open('assets/images/'+n,'rb').read()
    out.append('static const unsigned char img%d[%d] = {'%(i,len(d)))
    for k in range(0,len(d),24): out.append(','.join(str(b) for b in d[k:k+24])+',')
    out.append('};')
    tab.append('    { "%s", img%d, %d },'%(n,i,len(d)))
out.append('const ImageBuiltin image_builtin[] = {'); out+=tab; out.append('    { NULL, NULL, 0 }'); out.append('};')
open('src/images_gen.c','w').write('\n'.join(out)+'\n')
