from common import read,save,require,run,rpc,sat
from build import reference,cpp,digest
import struct

def header(b):
    return (struct.pack('<I',b['version'] & 0xffffffff)
            +bytes.fromhex(b['previousblockhash'])[::-1]
            +bytes.fromhex(b['merkleroot'])[::-1]
            +struct.pack('<III',b['time'],int(b['bits'],16),b['nonce']))

def check(b,raw,expected):
    data=header(b)
    require(len(data)==80 and data.hex()==raw.lower(),'Antraštės baitai nesutampa')
    result=digest(data)[::-1].hex()
    require(result==expected,'Bloko maiša nesutampa')
    changed=header(dict(b,nonce=b['nonce']^1))
    other=digest(changed)[::-1].hex()
    require(other!=result,'Nonce testas nepavyko')
    return {'header_hex':data.hex(),'rpc_hex':raw,'hash':result,'changed_nonce_hash':other}

def main():
    job=read('payment.json')
    block=rpc('getblock',job['block'],2)
    save('block.json',block)
    raw=rpc('getblockheader',job['block'],'false')
    report=check(block,raw,job['block'])
    ids=[tx['txid'] for tx in block['tx']]
    require('coinbase' in block['tx'][0]['vin'][0] and job['txid'] in ids[1:],'Trūksta mokėjimo')
    root=reference(ids)
    require(root==block['merkleroot'],'Nesutampa Merkle šaknis')
    total=sum(sat(o['value']) for tx in block['tx'] for o in tx['vout'])
    report.update(height=block['height'],txids=ids,root=root,total_sat=total)
    from build import EXE
    if EXE.exists():
        result=cpp(ids)
        require(result.returncode==0 and result.stdout.strip()==root,'C++ šaknis nesutampa')
        report['cpp']=True
    save('summary.json',report)
    print('Blokas',report['hash'],'išvestys',total,'sat. Antraštė ir Merkle OK')

if __name__=='__main__':
    run(main)
