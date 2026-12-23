#!/usr/bin/env python3
# يحوّل أصوات Last Shift (wav 22050 مونو 16bit) إلى native/gen/ls_audio.h (مصفوفة بايتات + جدول مواضع)
import sys,wave,glob,os
src=sys.argv[1]; names=sorted(os.path.basename(f)[:-4] for f in glob.glob(src+'/*.wav'))
data=bytearray(); idx=[]
for n in names:
    w=wave.open(f'{src}/{n}.wav'); assert w.getframerate()==22050 and w.getnchannels()==1 and w.getsampwidth()==2
    b=w.readframes(w.getnframes()); idx.append((len(data)//2,len(b)//2)); data+=b
g=os.path.join(os.path.dirname(__file__),'../native/gen/')
open(g+'ls_snd.h','w').write('// مولَّد بـ tools/make-ls-audio.py\n#pragma once\nenum LsSnd{'+','.join('SN_'+n.upper() for n in names)+',SN_COUNT};\n')
o=open(g+'ls_audio.h','w')
o.write('// مولَّد بـ tools/make-ls-audio.py — لا تعدّله يدوياً\n#pragma once\n#include <stdint.h>\n#include "ls_snd.h"\n')
o.write('static const uint32_t LSA_OFF[]={'+','.join(str(a) for a,_ in idx)+'};\nstatic const uint32_t LSA_LEN[]={'+','.join(str(b) for _,b in idx)+'};\n')
o.write('static const uint8_t LSA_DATA[]={'+','.join(str(x) for x in data)+'};\n')
