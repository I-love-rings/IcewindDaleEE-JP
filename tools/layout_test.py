# 折り返しの試験（ゲームは起動しない）。元の関数と自作版を icewind.exe のコードごと呼び出して比べる
import subprocess,struct,os,sys,tempfile,collections
from concurrent.futures import ThreadPoolExecutor
from ie import Key,GAME
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); W=os.path.join(R,'work','tmp'); os.makedirs(W,exist_ok=True)
FT=W+r'\meiryo.ttf'
if not os.path.exists(FT): open(FT,'wb').write(Key().get('meiryo','ttf'))
def run(texts,width,size,kind,tag='',extra=()):
    i=f'{W}\\in{tag}.bin'; o=f'{W}\\out{tag}_{kind}_{width}_{size}{"".join(map(str,extra))}.bin'
    if not os.path.exists(i) or tag=='x': open(i,'wb').write(b''.join(t.encode()+b'\0' for t in texts))
    p=subprocess.run([R+r'\test\test.exe',GAME+r'\icewind.exe',FT,i,o,str(width),str(size),kind,*map(str,extra)],capture_output=True,timeout=110)
    if p.returncode: raise Exception((kind,width,size,hex(p.returncode&0xffffffff),p.stdout.decode('utf8','replace')))
    b=open(o,'rb').read(); os.remove(o); r=[]; k=0
    while k<len(b):
        h=struct.unpack_from('<6i',b,k); k+=24; n=h[0]; v=struct.unpack_from(f'<{n*4}i',b,k); k+=16*n
        r.append((h,[v[j:j+4] for j in range(0,4*n,4)]))
    return r,p.stdout.decode('utf8','replace').strip()
def lines(t,rec):
    b=t.encode(); L=[]
    for g,x,p,q in rec[1:]:
        if g==-1: L.append([]); 
        elif g>=0: L[-1].append((b[p:p+4].decode('utf8','ignore')[0],x))
    return L
if __name__=='__main__':
    from pack import rows
    from ie import read_tlk
    JA=list(dict.fromkeys(v.replace('\\n','\n') for _,v in rows(R+'/text/dialog.tsv'))); EN=[x for x in dict.fromkeys(t[4].decode() for t in read_tlk(GAME+r'\lang\en_US\dialog.tlk')[1]) if x]
    CO=['^Rあかい^-文字、「^0xff00ff00みどり^-」です。'*4,'^A^B^-','','\n','\n\n','あ\n','「','「「「「「「「「「「「「','、、、、、、、、、、、、、、','ーーーーーーーーーーーーーーーーーーー','abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz','A\u00a0B\u00a0C\u00a0D'*9]
    for tag,T in (('ja',JA),('en',EN),('co',CO)): open(f'{W}\\in{tag}.bin','wb').write(b''.join(t.encode()+b'\0' for t in T))
    S=dict(ja=JA,en=EN,co=CO); J=[(w,s) for w,s in((90,12),(180,11),(300,14),(420,12),(700,18))]
    jobs=[(t,k,j,e) for t in S for j in J for k,e in (('o',()),('n',()),('p',()),('o',('X',)),('p',('X',)),('p',('MEIRYO2',2))) if not(e==('MEIRYO2',2) and t=='en')]
    # extra の 1 つ目があると英語用のフォント名（OTHER）、2 つ目は最大行数
    with ThreadPoolExecutor(6) as ex: Z=dict(zip(jobs,ex.map(lambda q:run(S[q[0]],*q[2],q[1],q[0],q[3])[0],jobs)))
    NS='、。，．・：；？！ー）］｝〉》」』】’”…‥ぁぃぅぇぉっゃゅょァィゥェォッャュョヶ)]},.:;!?%'; NE='（［｛〈《「『【‘“(['
    for t in S:
        for j in J:
            a,b,p=Z[t,'o',j,()],Z[t,'n',j,()],Z[t,'p',j,()]; T=S[t]
            rec=[i for i in range(len(T)) if a[i][1]!=b[i][1]]; bot=[i for i in range(len(T)) if a[i][1]==b[i][1] and a[i][0]!=b[i][0]]
            other=sum(x!=y for x,y in zip(Z[t,'o',j,('X',)],Z[t,'p',j,('X',)]))
            head=tail=over=lost=0; ex=[]
            for i,s in enumerate(T):
                L=lines(s,p[i][1]); ws=[r[1] for r in p[i][1] if r[0]==-1]
                got=''.join(c for l in L for c,_ in l); want=s.replace('\n','')
                if got.replace(' ','')!=want.replace(' ',''): lost+=1; ex.append(('欠け',i,s[:60]))
                src=s.split('\n'); starts={x[:1] for x in src}
                for n,l in enumerate(L):
                    if n and l and l[0][0] in NS and l[0][0] not in starts: head+=1; ex.append(('行頭',''.join(c for c,_ in L[n-1])[-14:],''.join(c for c,_ in l)[:10]))
                    if n<len(L)-1 and l and l[-1][0] in NE: tail+=1; ex.append(('行末',''.join(c for c,_ in l)[-14:]))
                    if ws[n]>j[0]: over+=1; ex.append(('はみ出し',ws[n],''.join(c for c,_ in l)[:50]))
            print(t,j,f'文{len(T)} 元と自作の位置の違い{len(rec)} 高さだけ違い{len(bot)} 英語フォントの違い{other} | 行頭{head} 行末{tail} はみ出し{over} 欠け{lost}')
            if t!='en':
                for x in ex[:4]: print('     ',x)
            for i in rec[:2]: print('      位置',i,a[i][0],b[i][0],repr(T[i][:80]))
