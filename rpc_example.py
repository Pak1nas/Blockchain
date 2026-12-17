from common import rpc,save,now,run,require

def info(stage='current'):
    chain=rpc('getblockchaininfo')
    require(chain['chain']=='regtest','Reikalingas regtest')
    network=rpc('getnetworkinfo')
    links=rpc('getconnectioncount')
    result={'utc':now(),'blockchain':chain,'network':network,'connections':links}
    save(stage+'.json',result)
    print(result['utc'],chain['chain'],'blocks',chain['blocks'],'headers',chain['headers'],
          'IBD',chain['initialblockdownload'],'version',network['version'],'connections',links)
    return result

if __name__=='__main__':
    run(info)
