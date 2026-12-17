from common import rpc,save,read,sat,require,run,ROOT
from build import digest

# Nuskaitome CompactSize ir praleidžiame kintamo ilgio laukus.
def compact(data,pos):
    first=data[pos]
    if first<253:
        return first,pos+1
    length={253:2,254:4,255:8}[first]
    end=pos+1+length
    require(end<=len(data),'Trūksta CompactSize baitų')
    return int.from_bytes(data[pos+1:end],'little'),end

def skip(data,pos):
    n,pos=compact(data,pos)
    require(pos+n<=len(data),'Nepilnas skriptas')
    return pos+n

def base_bytes(data):
    require(len(data)>=10,'Trumpa transakcija')
    witness=data[4:6]==b'\x00\x01'
    start=6 if witness else 4
    count,pos=compact(data,start)
    require(count>0,'Nėra įvesčių')
    for _ in range(count):
        pos=skip(data,pos+36)+4
    outputs,pos=compact(data,pos)
    for _ in range(outputs):
        pos=skip(data,pos+8)
    end=pos
    if witness:
        for _ in range(count):
            items,pos=compact(data,pos)
            for _ in range(items):
                pos=skip(data,pos)
    require(pos+4==len(data),'Netinka locktime vieta')
    return data[:4]+data[start:end]+data[pos:]

def metrics(tx):
    data=bytes.fromhex(tx['hex'])
    base=base_bytes(data)
    weight=3*len(base)+len(data)
    values={'txid':digest(base)[::-1].hex(),'hash':digest(data)[::-1].hex(),
            'size':len(data),'weight':weight,'vsize':(weight+3)//4}
    for key,value in values.items():
        require(value==tx[key],'Nesutampa '+key)
    values['base_size']=len(base)
    values['inputs']=[{'scriptSig':v.get('scriptSig',{}).get('hex',v.get('coinbase','')),
                       'txinwitness':v.get('txinwitness',[])} for v in tx['vin']]
    return values

def analyze(tx,prevouts,recipient,fee):
    previous={(u['txid'],u['vout']):u for u in prevouts}
    inputs=[]
    for v in tx['vin']:
        require('coinbase' not in v,'Coinbase mokestis neskaičiuojamas')
        key=(v['txid'],v['vout'])
        require(key in previous,'Nerasta ankstesnė išvestis '+str(key))
        u=previous[key]
        inputs.append({'txid':key[0],'vout':key[1],'sat':sat(u['amount']),
                       'address':u.get('address'),'script':u.get('scriptPubKey'),'source':'prevouts.json'})
    outputs=[]
    for v in tx['vout']:
        script=v['scriptPubKey']
        address=script.get('address')
        role='gavėjas' if address==recipient else 'kita išvestis'
        outputs.append({'n':v['n'],'sat':sat(v['value']),'type':script['type'],'address':address,'role':role})
    require(sum(o['sat'] for o in outputs if o['role']=='gavėjas')==100000000,'Nesutampa gavėjo suma')
    a=sum(i['sat'] for i in inputs)
    b=sum(o['sat'] for o in outputs)
    require(a-b==abs(sat(fee)) and sat(fee)<0,'Nesutampa MIF mokestis')
    return {'inputs':inputs,'outputs':outputs,'input_sat':a,'output_sat':b,
            'fee_sat':a-b,'wallet_fee_sat':sat(fee),'sat_vB':(a-b)/tx['vsize']}

def main():
    job=read('payment.json')
    raw=rpc('getrawtransaction',job['txid'],'false',job['block'])
    tx=rpc('decoderawtransaction',raw)
    tx['hex']=raw
    require(tx['txid']==job['txid'],'Kita transakcija')
    save('decoded.json',tx)
    fee=rpc('gettransaction',job['txid'],wallet='MIF')['fee']
    report=analyze(tx,read('prevouts.json'),job['recipient'],fee)
    for i in report['inputs']:
        if i['script']:
            i['type']=rpc('decodescript',i['script']).get('type')
    for out in report['outputs']:
        if out['address'] and out['role']!='gavėjas':
            if rpc('getaddressinfo',out['address'],wallet='MIF')['ismine']:
                out['role']='MIF grąža'
    report['segwit']=metrics(tx)
    require(any(i['txinwitness'] for i in report['segwit']['inputs']),'Nėra witness')
    source=ROOT/'lecture.hex'
    if not source.exists():
        source=ROOT/'legacy.hex'
    report['legacy_source']=source.name
    legacy=source.read_text().strip()
    old=rpc('decoderawtransaction',legacy)
    old['hex']=legacy
    save('legacy.json',old)
    report['legacy']=metrics(old)
    require(old['txid']==old['hash'] and old['size']==old['vsize'],'Reikia legacy pavyzdžio')
    save('transaction.json',report)
    print('Mokestis',report['input_sat'],'-',report['output_sat'],'=',report['fee_sat'],'sat',report['sat_vB'],'sat/vB')
    for o in report['outputs']:
        print(o)

if __name__=='__main__':
    run(main)
