import sys
import clang.cindex as ci
SIM='/tmp/mut/pristine/FeloniousSim'
ARGS=['-std=c++20','-x','c++','-I',f'{SIM}/Source/FeloniousSim/Public','-I',f'{SIM}/Tests','-I',f'{SIM}/Source/FeloniousSim/Private','-resource-dir','/usr/lib/llvm-18/lib/clang/18']
path=f'{SIM}/{sys.argv[1]}'; line=int(sys.argv[2])
tu=ci.Index.create().parse(path,args=ARGS)
src=open(path,'rb').read()
def walk(c,d=0):
    for ch in c.get_children():
        if ch.location.file and ch.location.file.name!=path: continue
        if ch.extent.start.line<=line<=ch.extent.end.line:
            if ch.extent.start.line==line: print('  '*d,ch.kind.name,repr(src[ch.extent.start.offset:ch.extent.end.offset].decode()[:90]),ch.type.spelling[:40])
            walk(ch,d+1)
walk(tu.cursor)
