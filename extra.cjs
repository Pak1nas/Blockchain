const {test}=require('node:test');
const assert=require('node:assert/strict');
const {deploy,ganache,options,price}=require('./core.cjs');

for(const who of ['client','worker']){
  test('Po septynių parų ginčą užbaigia '+who,async t=>{
    const rpc=ganache.provider(options);
    t.after(async()=>{await rpc.disconnect();});
    const env=await deploy(rpc);
    const {contract:c,client,worker,judge,other,provider}=env;
    const a=c.connect(client),b=c.connect(worker);
    await (await a.fund({value:price})).wait();
    await (await b.accept()).wait();
    await (await b.submit('Maketas v1')).wait();
    await (await a.dispute('Trūksta ekrano')).wait();
    const party=c.connect(env[who]);
    const reject=e=>e.code==='CALL_EXCEPTION';
    await assert.rejects(party.closeDispute.staticCall(),reject);
    await rpc.request({method:'evm_increaseTime',params:[7*86400+1]});
    await rpc.request({method:'evm_mine',params:[]});
    await assert.rejects(c.connect(other).closeDispute.staticCall(),reject);
    await assert.rejects(c.connect(judge).resolve.staticCall(100),reject);
    assert.equal(await c.stage(),4n);
    assert.equal(await provider.getBalance(c.target),price);
    await (await party.closeDispute()).wait();
    await assert.rejects(party.closeDispute.staticCall(),reject);
    assert.equal(await c.credit(client.address),price/2n);
    assert.equal(await c.credit(worker.address),price/2n);
    await (await a.withdraw()).wait();
    await (await b.withdraw()).wait();
    assert.equal(await provider.getBalance(c.target),0n);
  });
}
