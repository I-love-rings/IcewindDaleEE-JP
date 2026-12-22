"""配布用フォルダと zip を作る"""
import os,shutil,re,zipfile
from pack import VER
N=f'IcewindDaleEE_JP_v{VER}'; D=f'../dist/{N}'
if os.path.isdir(D): shutil.rmtree(D)
os.makedirs(D); shutil.copyfile('../build/version.dll',D+'/version.dll')
t=open('../docs/README.txt',encoding='utf8').read().replace('{VERSION}',VER)
t=t.replace('='*56,'='*50); open(D+'/README.txt','w',encoding='utf-8-sig',newline='\r\n').write(t)
z=f'../dist/{N}.zip'
with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as f:
    for r,_,fs in os.walk(D):
        for x in fs: p=os.path.join(r,x); f.write(p,os.path.relpath(p,D).replace('\\','/'))
for i in zipfile.ZipFile(z).infolist(): print(i.filename,i.file_size)
print(z,os.path.getsize(z))
