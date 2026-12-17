from common import *
import tempfile,time,platform,shutil
import rpc_example

def snapshot(txid):
    return {'utc':now(),'mempool':rpc('getmempoolinfo'),'txids':rpc('getrawmempool'),
            'wallet':rpc('gettransaction',txid,wallet='student')}

def experiment():
    info=rpc_example.info('start')
    require(info['blockchain']['blocks']==0 and info['connections']==0,'Tikimasi naujos izoliuotos grandinės')
    for name in ['MIF','student']:
        rpc('createwallet','wallet_name='+name,'load_on_startup=true')
    miner=rpc('getnewaddress','mining','bech32',wallet='MIF')
    recipient=rpc('getnewaddress','payment','bech32',wallet='student')
    rpc('generatetoaddress',101,miner)
    balance=rpc('getbalances',wallet='MIF')
    save('balances.json',balance)
    require(sat(balance['mine']['trusted'])==5000000000 and sat(balance['mine']['immature'])==500000000000,'Patikrink atlygio brandą')
    save('prevouts.json',rpc('listunspent',wallet='MIF'))
    txid=rpc('sendtoaddress','address='+recipient,'amount=1','fee_rate=2',wallet='MIF')
    before=snapshot(txid)
    save('before.json',before)
    require(txid in before['txids'] and before['wallet']['confirmations']==0,'Mokėjimas nerastas mempool')
    mined=rpc('generatetoaddress',1,miner)
    block=rpc('getbestblockhash')
    require(block==mined[0],'Pasikeitė viršūnė')
    save('payment.json',{'block':block,'txid':txid,'recipient':recipient,'utc':now()})
    after=snapshot(txid)
    save('after.json',after)
    require(after['wallet']['confirmations']>=1 and txid not in after['txids'],'Patikrink patvirtinimą')
    print('Mempool:',before['mempool']['size'],'->',after['mempool']['size'],'Txid:',txid)
    rpc_example.info()
    if (ROOT/'rpc_transaction.py').is_file():
        import rpc_transaction
        rpc_transaction.main()
    if (ROOT/'rpc_block.py').is_file():
        import rpc_block
        rpc_block.main()
    if (ROOT/'report.py').is_file():
        import report
        report.main()

def main():
    require(NODE.exists() and CLI.exists(),'Pirmiausia paleisk setup_core.py')
    require(not OUT.exists(),'Jau yra results. Pervadink jį prieš naują bandymą.')
    data=Path(tempfile.mkdtemp(prefix='MIF-regtest-',dir=Path.home()))
    CURRENT.write_text(str(data),encoding='utf8')
    versions={'os':platform.platform(),'python':platform.python_version(),'utc':now()}
    for binary in [NODE,CLI]:
        versions[binary.name]=subprocess.check_output([str(binary),'--version'],text=True).splitlines()[0]
    save('versions.json',versions)
    for name in ['verification.txt','build-info.txt']:
        if (ROOT/name).exists():
            shutil.copy(ROOT/name,OUT/name)
    print('Duomenų katalogas',data)
    process=subprocess.Popen([str(NODE),'-regtest','-datadir='+str(data),'-rpcport=18443',
                              '-connect=0','-listen=0','-printtoconsole=0'])
    try:
        rpc('getblockchaininfo',wait=True)
        require(process.poll() is None,'Nepavyko paleisti savo mazgo')
        experiment()
        if '--hold' in sys.argv:
            input('Mazgas veikia. Kitame terminale paleisk RPC programas. Enter sustabdys mazgą.')
    finally:
        if process.poll() is None and (data/'regtest'/'.cookie').exists() and CURRENT.read_text(encoding='utf8')==str(data):
            rpc('stop')
            process.wait(timeout=60)

if __name__=='__main__':
    run(main)
