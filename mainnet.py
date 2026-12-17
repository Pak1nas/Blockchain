"""Tik skaitymas. Naudok jau turimą mainnet mazgą arba išsaugotą RPC antraštę."""
from common import CLI,run,require,sys,json,subprocess,Path,save
from build import cpp,V

def main():
    if len(sys.argv)==2:
        header=json.loads(Path(sys.argv[1]).read_text(encoding='utf-8-sig'))
    else:
        def cli(*args):
            return subprocess.check_output([str(CLI),'-chain=main',*args],text=True,timeout=30).strip()
        block=cli('getblockhash','100000')
        header=json.loads(cli('getblockheader',block))
        require(header['hash']==block,'Kita antraštė')
    require(header['height']==100000 and header['merkleroot']==V[4]==cpp(V[:4]).stdout.strip(),'Antraštė nesutampa')
    Path('mainnet-100000.json').write_text(json.dumps(header,indent=2))
    print('100000 RPC OK',header['merkleroot'])

if __name__=='__main__':
    run(main)
