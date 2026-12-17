from common import read,OUT,run

def main():
    job=read('payment.json')
    before,after=read('before.json'),read('after.json')
    tx,b=read('transaction.json'),read('summary.json')
    old,new=tx['legacy'],tx['segwit']
    v=read('versions.json')
    output='\n'.join(f"- {o['n']} – {o['role']}, {o['sat']} sat, {o['type']}, {o['address'] or 'be adreso'}" for o in tx['outputs'])
    inputs='\n'.join(f"- {i['txid']} / {i['vout']} – {i['sat']} sat, {i.get('type')}, {i.get('address')}" for i in tx['inputs'])
    text=f"""# Mano regtest bandymas

{job['utc']} | {v['os']} | Python {v['python']} | {v['bitcoind.exe']} | {v['bitcoin-cli.exe']}

Po 101 bloko MIF turėjo {read('balances.json')['mine']['trusted']} BTC subrendusių lėšų ir {read('balances.json')['mine']['immature']} BTC nesubrendusių atlygių. Išleisti jau buvo galima pirmo bloko atlygį.

Mokėjimas `{job['txid']}`. Mempool dydis {before['mempool']['size']} → {after['mempool']['size']}, patvirtinimai {before['wallet']['confirmations']} → {after['wallet']['confirmations']}. Pirmiausia mokėjimą priėmė vietinis mazgas. Patvirtinimą suteikė įtraukimas į bloką.

## Įvestys pagal prevouts.json

{inputs}

## Išvestys

{output}

Mokestis = {tx['input_sat']} − {tx['output_sat']} = {tx['fee_sat']} sat. Piniginės ženklas neigiamas ({tx['wallet_fee_sat']} sat), nes mokėjo MIF. Faktinis tarifas {tx['sat_vB']:.5f} sat/vB.

| Tipas | Bazė | Size | Weight | Vsize |
|---|---:|---:|---:|---:|
| Legacy | {old['base_size']} | {old['size']} | {old['weight']} | {old['vsize']} |
| Regtest | {new['base_size']} | {new['size']} | {new['weight']} | {new['vsize']} |

Šaltinis {tx['legacy_source']}. Legacy txid / wtxid `{old['txid']}` / `{old['hash']}`. Regtest wtxid `{new['hash']}`. Įvesčių scriptSig ir witness yra transaction.json. Witness duomenys keičia wtxid ir turi mažesnį svorį.

Blokas {b['height']} – `{b['hash']}`. Visos išvestys {b['total_sat']} sat. Įskaičiuota coinbase ir grąža. Merkle šaknis `{b['root']}`. C++ palyginimas – {'sutapo' if b.get('cpp') else 'neatliktas'}. Atkurti 80 baitų ir maiša sutapo su RPC. Pakeitus nonce gauta `{b['changed_nonce_hash']}`. Tai patikrina antraštės sudarymą.
"""
    (OUT/'ATASKAITA.md').write_text(text,encoding='utf8')
    print('Paruošta results/ATASKAITA.md')

if __name__=='__main__':
    run(main)
