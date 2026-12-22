# 本物の version.dll の公開関数を全部調べ、転送するだけのコードと .def を作る → build/proxy.c, build/version.def
import struct,os
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
b=open('C:/Windows/System32/version.dll','rb').read()
pe=struct.unpack_from('<I',b,60)[0];n=struct.unpack_from('<H',b,pe+6)[0];opt=struct.unpack_from('<H',b,pe+20)[0]
sec=[struct.unpack_from('<8sIIII',b,pe+24+opt+40*i) for i in range(n)]
def off(v):
    for _,vs,va,rs,rp in sec:
        if va<=v<va+max(vs,rs): return v-va+rp
ex=off(struct.unpack_from('<I',b,pe+24+112)[0])
base,nf,nn,af,an,ao=struct.unpack_from('<IIIIII',b,ex+16)
L=[]
for i in range(nn):
    p=off(struct.unpack_from('<I',b,off(an)+4*i)[0]);L.append((struct.unpack_from('<H',b,off(ao)+2*i)[0]+base,b[p:b.index(b'\0',p)].decode()))
assert nf==nn,'名前のない公開関数がある'
c='/* tools/gen_proxy.py が作る */\n#include <windows.h>\nstatic FARPROC f[%d];\nstatic const char *const n[]={%s};\n'%(nn,','.join('"%s"'%x for _,x in L))
c+='void proxy_init(void){WCHAR p[MAX_PATH+16];HMODULE h;int i;lstrcpyW(p+GetSystemDirectoryW(p,MAX_PATH),L"\\\\version.dll");h=LoadLibraryW(p);for(i=0;h&&i<%d;i++)f[i]=GetProcAddress(h,n[i]);}\n'%nn
for i in range(nn): c+='__attribute__((naked)) void e%d(void){__asm__ volatile("jmp *%%0"::"m"(f[%d]));}\n'%(i,i)
os.makedirs(R+'/build',exist_ok=True)
open(R+'/build/proxy.c','w').write(c)
open(R+'/build/version.def','w').write('LIBRARY version\nEXPORTS\n'+''.join(f'    {x}=e{i} @{o}\n' for i,(o,x) in enumerate(L)))
print(nn,'個')
