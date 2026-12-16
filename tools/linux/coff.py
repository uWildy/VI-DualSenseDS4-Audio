from ctypes import CDLL,c_char_p as S,c_void_p as P,c_int as I,byref,c_size_t
from pathlib import Path
import re
def assemble(code,name):
    lib=CDLL('libLLVM-19.so')
    def fn(n,res,*ty):
        f=getattr(lib,'LLVM'+n);f.argtypes=ty;f.restype=res;return f
    for part in ('TargetInfo','Target','TargetMC','AsmPrinter','AsmParser'):
        fn('InitializeX86'+part,None)()
    triple=b'x86_64-pc-windows-msvc'
    m=fn('ModuleCreateWithName',P,S)(b'overlay')
    fn('SetTarget',None,P,S)(m,triple)
    tgt=P();err=S()
    assert not fn('GetTargetFromTriple',I,S,P,P)(triple,byref(tgt),byref(err))
    tm=fn('CreateTargetMachine',P,P,S,S,S,I,I,I)(tgt,triple,b'generic',b'',2,0,0)
    src=code.encode()
    fn('SetModuleInlineAsm2',None,P,S,c_size_t)(m,src,len(src))
    if fn('TargetMachineEmitToFile',I,P,P,S,I,P)(tm,m,name.encode(),1,byref(err)):raise RuntimeError(err.value)
    fn('DisposeTargetMachine',None,P)(tm);fn('DisposeModule',None,P)(m)
src=Path('ui.s').read_text()
res=[];pro=False;saved=0
for l in src.splitlines():
    t=l.strip()
    if t.startswith(('.file','.size','.local','.section\t.note')):continue
    if t.startswith('.type'):
        if '@function' in t:func=t.split()[1].rstrip(',')
        continue
    if t.startswith('.section'):
        assert 'rodata' in t or 'data.rel.ro' in t
        res.append('.section .rdata,"dr"');continue
    if t.startswith('.comm'):
        name,num,a=t.split()[1].split(',')
        res.extend(['.bss','.balign '+a,name+':','.zero '+num]);continue
    if t=='.cfi_startproc':
        res.append('.seh_proc '+func);pro=True;count=0;continue
    if t=='.cfi_endproc':
        assert not pro;res.append('.seh_endproc');continue
    if t.startswith('.cfi_'):continue
    if pro:
        m=re.fullmatch(r'movaps\s+(%xmm(?:[6-9]|1\d)), (\d+)\(%rsp\)',t)
        if t.startswith('pushq'):
            res.extend([l,'.seh_pushreg '+t.split()[1]]);count+=1;continue
        if t.startswith('subq') and t.endswith(', %rsp'):
            res.extend([l,'.seh_stackalloc '+t.split('$')[1].split(',')[0]]);continue
        if m:
            res.extend([l,'.seh_savexmm '+m[1]+', '+m[2]]);count+=1;continue
        saved+=count;res.append('.seh_endprologue');pro=False
    res.append(l.replace('@PLT','').replace('.string\t','.asciz\t').replace('.align\t','.balign\t'))
assert saved==src.count('.cfi_offset'),(saved,src.count('.cfi_offset'))
code='\n'.join(res)+'\n'
Path('overlay.asm').write_text(code)
assemble(code,'overlay.obj')
assemble('.text\n'+''.join('.globl '+x+'\n'+x+':\n ret\n' for x in Path('kernel.def').read_text().splitlines()[2:]),'exports.obj')
