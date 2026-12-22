"""Infinity Engine の KEY/BIF/TLK を読むだけの道具"""
import struct, os
GAME=os.environ.get("IWDEE_DIR") or r"D:\Amazon Games\Library\Icewind Dale - Enhanced Edition"   # ゲームのフォルダ
EXT={1:'bmp',2:'mve',4:'wav',5:'wfx',6:'plt',0x3e8:'bam',0x3e9:'wed',0x3ea:'chu',0x3eb:'tis',0x3ec:'mos',0x3ed:'itm',0x3ee:'spl',0x3ef:'bcs',0x3f0:'ids',0x3f1:'cre',0x3f2:'are',0x3f3:'dlg',0x3f4:'2da',0x3f5:'gam',0x3f6:'sto',0x3f7:'wmp',0x3f8:'chr',0x3f9:'bs',0x3fa:'chr2',0x3fb:'vvc',0x3fc:'vef',0x3fd:'pro',0x3fe:'bio',0x3ff:'wbm',0x400:'fnt',0x402:'gui',0x403:'sql',0x404:'pvrz',0x405:'glsl',0x408:'menu',0x409:'lua',0x40a:'ttf',0x40b:'png',0x44c:'bah',0x802:'ini',0x803:'src',0x804:'maze'}
class Key:
    def __init__(s,game=GAME):
        s.game=game; d=open(os.path.join(game,'chitin.key'),'rb').read()
        nb,nr,ob,orr=struct.unpack_from('<IIII',d,8)
        s.bifs=[]
        for i in range(nb):
            _,o,l,_l=struct.unpack_from('<IIHH',d,ob+12*i)
            s.bifs.append(d[o:o+l].split(b'\0')[0].decode().replace('/','\\'))
        s.res={}
        for i in range(nr):
            n,t,loc=struct.unpack_from('<8sHI',d,orr+14*i)
            s.res[(n.split(b'\0')[0].decode('latin1').lower(),EXT.get(t,hex(t)))]=loc
        s.cache={}
    def _bif(s,i):
        if i not in s.cache:
            p=os.path.join(s.game,s.bifs[i]); f=open(p,'rb')
            h=f.read(20); assert h[:8]==b'BIFFV1  ',(p,h[:8])
            nf,nt,of=struct.unpack_from('<III',h,8)
            f.seek(of); t=f.read(nf*16); tab={}
            for k in range(nf):
                loc,o,sz,ty,_=struct.unpack_from('<IIIHH',t,16*k); tab[loc&0x3fff]=(o,sz)
            s.cache[i]=(f,tab)
        return s.cache[i]
    def get(s,name,ext):
        loc=s.res[(name.lower(),ext)]; f,tab=s._bif(loc>>20)
        o,sz=tab[loc&0x3fff]; f.seek(o); return f.read(sz)
    def bifof(s,name,ext): return s.bifs[s.res[(name.lower(),ext)]>>20]
def read_tlk(p):
    d=open(p,'rb').read(); assert d[:8]==b'TLK V1  '
    lang,n,so=struct.unpack_from('<HII',d,8); out=[]
    for i in range(n):
        fl,snd,vol,pit,o,l=struct.unpack_from('<H8sIIII',d,18+26*i)
        out.append((fl,snd,vol,pit,d[so+o:so+o+l]))
    return lang,out
