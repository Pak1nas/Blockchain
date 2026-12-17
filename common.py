from pathlib import Path
from datetime import datetime,timezone
from decimal import Decimal
import subprocess,json,sys
from build import ROOT,require
from setup_core import BIN

CLI=BIN/'bitcoin-cli.exe'
NODE=BIN/'bitcoind.exe'
CURRENT=Path.home()/'MIF-BTC-tools'/'current.txt'
OUT=ROOT/'results'

def now():
    return datetime.now(timezone.utc).isoformat()

def read(name):
    return json.loads((OUT/name).read_text(encoding='utf8'),parse_float=Decimal)

def save(name,value):
    OUT.mkdir(exist_ok=True)
    (OUT/name).write_text(json.dumps(value,default=str,indent=2,ensure_ascii=False),encoding='utf8')

def rpc(method,*args,wallet=None,wait=False):
    if not CURRENT.exists():
        raise ValueError('Nėra laboratorijos. Paleisk lab.py.')
    datadir=CURRENT.read_text(encoding='utf8')
    cmd=[str(CLI),'-regtest','-datadir='+datadir,'-rpcport=18443','-rpcclienttimeout=30']
    if wait:
        cmd+=['-rpcwait','-rpcwaittimeout=45']
    if wallet:
        cmd+=['-rpcwallet='+wallet]
    if args and '=' in str(args[0]):
        cmd+=['-named']
    result=subprocess.run(cmd+[method,*map(str,args)],text=True,encoding='utf8',errors='replace',capture_output=True,timeout=65)
    if result.returncode:
        raise ValueError(method+' RPC: '+result.stderr.strip())
    raw=result.stdout.strip()
    if raw.startswith(('{','[')):
        return json.loads(raw,parse_float=Decimal)
    if method=='getconnectioncount':
        return int(raw)
    return raw

def run(fn):
    try:
        fn()
    except (OSError,ValueError,KeyError,IndexError,TypeError,subprocess.SubprocessError) as error:
        sys.exit('Klaida. Patikrink mazgą, failus ir RPC duomenis. '+str(error))

def sat(value):
    amount=Decimal(str(value))*100000000
    require(amount==int(amount),'Daugiau nei 8 skaičiai po kablelio')
    return int(amount)
