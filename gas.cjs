const fs = require('node:fs');
const {deploy,ganache,options,price} = require('./core.cjs');

async function main(){
  const rpc=ganache.provider(options);
  try{
    const {contract:c,client,worker}=await deploy(rpc);
    const a=c.connect(client),b=c.connect(worker);
    const rows=[];
    async function record(name,promise){
      const tx=await promise;
      const r=await tx.wait();
      const raw=await rpc.request({method:'eth_getTransactionReceipt',params:[r.hash]});
      if(r.status!==1) throw Error('Transakcija nepavyko');
      const gas=BigInt(raw.gasUsed), rate=BigInt(raw.effectiveGasPrice);
      rows.push({name,hash:r.hash,gasUsed:Number(gas),effectiveGasPriceWei:String(rate),
        feeWei:String(gas*rate),valueWei:String(tx.value)});
    }
    await record('fund',a.fund({value:price}));
    await record('accept',b.accept());
    await record('submit',b.submit('Maketas v1'));
    await record('approve',a.approve());
    await record('withdraw',b.withdraw());
    const call={to:c.target,data:c.interface.encodeFunctionData('stage')};
    const result=await rpc.request({method:'eth_call',params:[call,'latest']});
    const report={chainId:31337,contract:c.target,rows,call,result,stage:Number(BigInt(result))};
    fs.mkdirSync('docs',{recursive:true});
    fs.writeFileSync('docs/gas.json',JSON.stringify(report,null,2));
    console.table(rows.map(({name,gasUsed,feeWei})=>({name,gasUsed,feeWei})));
    console.log('eth_call stage =',report.stage);
  }finally{await rpc.disconnect();}
}
main().catch(e=>{console.error(e);process.exitCode=1;});
