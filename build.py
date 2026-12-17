from pathlib import Path
import os, subprocess, shutil, platform, sys
from tempfile import TemporaryDirectory
from hashlib import sha256
ROOT=Path(__file__).resolve().parent
EXE=ROOT/'merkle.exe'
V=(ROOT/'block100000.txt').read_text().split()

def digest(b):
    return sha256(sha256(b).digest()).digest()

def reference(ids):
    row=[bytes.fromhex(t)[::-1] for t in ids]
    if not row:
        raise ValueError('Trūksta txid')
    while len(row)>1:
        if len(row)%2:
            row.append(row[-1])
        row=[digest(row[i]+row[i+1]) for i in range(0,len(row),2)]
    return row[0][::-1].hex()

def cpp(ids):
    return subprocess.run([str(EXE)],input='\n'.join(ids),capture_output=True,text=True)

def require(condition,message):
    if not condition:
        raise ValueError(message)

def test():
    ids=V[:4]+['01'*32]
    for n in range(1,6):
        result=cpp(ids[:n])
        require(result.returncode==0 and result.stdout.strip()==reference(ids[:n]),f'{n} lapai')
    require(reference(ids[:4])==V[4],'100000 šaknis')
    for bad in [[],['12'],['ff'*33],['zz'*32]]:
        require(cpp(bad).returncode!=0,'Priimta bloga įvestis')
    for changed in [ids[1:2]+ids[:1]+ids[2:4],['00'*32]+ids[1:4],
                    [bytes.fromhex(x)[::-1].hex() for x in ids[:4]]]:
        require(cpp(changed).stdout.strip()==reference(changed)!=V[4],'Nepastebėtas pokytis')
    print('Merkle OK | 100000 |',V[4])

def build():
    os.chdir(ROOT)
    if os.name=='nt':
        os.environ['PATH']+=os.pathsep+r'C:\Program Files\CodeBlocks\MinGW\bin'
    if not shutil.which('g++'):
        raise SystemExit('Reikia g++ ir gcc. Patikrink CodeBlocks MinGW kelią.')
    version=subprocess.check_output(['g++','--version'],text=True).splitlines()[0]
    with TemporaryDirectory() as temp:
        if '--full' in sys.argv:
            import shlex
            flags=shlex.split(subprocess.check_output(['pkg-config','--cflags','--libs','libbitcoin-system'],text=True))
            subprocess.run(['g++','-std=c++17','-O2','-DFULL_LIBBITCOIN','merkle.cpp','-o',str(EXE),*flags],check=True)
        else:
            objects=[]
            for name in ['sha256','zeroize']:
                obj=str(Path(temp)/(name+'.o'))
                subprocess.run(['gcc','-O2','-c','libsrc/'+name+'.c','-o',obj],check=True)
                objects.append(obj)
            subprocess.run(['g++','-std=c++17','-O2','merkle.cpp',*objects,'-o',str(EXE)],check=True)
    test()
    info=platform.platform()+' | Python '+platform.python_version()+' | '+version+' | '+('libbitcoin-system' if '--full' in sys.argv else 'Libbitcoin SHA256_')
    print(info)
    (ROOT/'build-info.txt').write_text(info+'\n'+V[4]+'\n',encoding='utf8')

if __name__=='__main__':
    build()
