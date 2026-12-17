const {test} = require('node:test');
const assert = require('node:assert/strict');
const {deploy,ganache,options,price} = require('./core.cjs');

async function setup(t) {
  const rpc = ganache.provider(options);
  t.after(async()=>{await rpc.disconnect();});
  const env = await deploy(rpc);
  const c = env.contract;
  return {...env,rpc,c,a:c.connect(env.client),b:c.connect(env.worker),
    j:c.connect(env.judge),x:c.connect(env.other)};
}
async function ok(promise) {
  const receipt = await (await promise).wait();
  assert.equal(receipt.status,1);
  return receipt;
}
async function rejected(action) {
  await assert.rejects(action,e=>e.code==='CALL_EXCEPTION');
}

test('Atlygis skiriamas ir atsiimamas tik kartą',async t=>{
  const {c,a,b,worker,provider} = await setup(t);
  await ok(a.fund({value:price}));
  await ok(b.accept());
  await ok(b.submit('Maketas v1'));
  const r = await ok(a.approve());
  assert.equal(r.logs[1].fragment.name,'Allocated');
  assert.equal(await c.stage(),5n);
  assert.equal(await c.credit(worker.address),price);
  assert.equal(await provider.getBalance(c.target),price);
  await ok(b.withdraw());
  await rejected(b.withdraw());
  assert.equal(await provider.getBalance(c.target),0n);
});

test('Svetima paskyra negali priimti darbo',async t=>{
  const {c,a,x,provider} = await setup(t);
  await ok(a.fund({value:price}));
  await rejected(x.accept());
  assert.equal(await c.stage(),1n);
  assert.equal(await provider.getBalance(c.target),price);
});
