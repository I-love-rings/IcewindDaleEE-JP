"""text/dialog.tsv と text/ui.tsv から、DLL に埋め込むデータを build/ に作る（ゲーム本体が要る）
   dialog.tsv：番号[,番号…]<TAB>訳（\\n は改行、\\t はタブ、\\\\ は \\）。ui.tsv：項目名<TAB>訳（Lua の文字列の書き方）"""
import re,os,struct,sys
from ie import GAME,Key,read_tlk
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/'
VER=re.search(r'"ProductVersion", "(\d+\.\d+\.\d+)',open(R+'src/version.rc',encoding='utf8').read())[1]
UN={'n':'\n','t':'\t','\\':'\\'}
def rows(p): return [l.rstrip('\n').split('\t',1) for l in open(p,encoding='utf8') if '\t' in l]
def main(out=R+'build'):
    lang,T=read_tlk(GAME+r'\lang\en_US\dialog.tlk'); D={}
    for k,v in rows(R+'text/dialog.tsv'):
        b=re.sub(r'\\(.)',lambda m:UN[m[1]],v).replace('{VERSION}',VER).encode()
        for i in k.split(','): D[int(i)]=b
    pool=bytearray(); pp={}; tab=bytearray()
    for i,b in sorted(D.items()):
        if b not in pp: pp[b]=len(pool); pool+=b
        tab+=struct.pack('<III',i,pp[b],len(b))
    os.makedirs(out+'/override',exist_ok=True)
    open(out+'/jp.bin','wb').write(struct.pack('<4sIII',b'IWJ1',len(D),len(pool),len(T))+tab+pool)
    ui=dict(rows(R+'text/ui.tsv')); src=Key().get('l_en_us','lua').decode('utf8').replace('\r\n','\n')
    L=re.sub(r'^(\s*)(\w+)(\s*=\s*)"((?:[^"\\]|\\.)*)"',lambda m:f'{m[1]}{m[2]}{m[3]}"{ui[m[2]]}"' if m[2] in ui else m[0],src,flags=re.M)
    open(out+'/override/L_ja_JP.lua','w',encoding='utf8',newline='\n').write(L)
    open(out+'/override/M_JAJP.lua','w',encoding='utf8',newline='\n').write(open(R+'tools/M_JAJP.lua',encoding='utf8').read())
    print('訳',len(D),'画面の文字',len(ui),'版',VER)
if __name__=='__main__': main(*sys.argv[1:])
