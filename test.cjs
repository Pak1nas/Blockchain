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

test('Skirtingi adresai ir teigiama kaina',async t=>{
  const {factory,roles} = await setup(t);
  const [a,b,j] = roles;
  await rejected(factory.deploy(a,a,j,'Darbas',price));
  await rejected(factory.deploy(a,b,j,'Darbas',0));
  await rejected(factory.deploy(a,b,'0x'+'0'.repeat(40),'Darbas',price));
});

test('Tik užsakovas gali rezervuoti tikslią sumą',async t=>{
  const {c,a,x,provider} = await setup(t);
  await rejected(x.fund({value:price}));
  await rejected(a.fund({value:price-1n}));
  await rejected(a.fund({value:price+1n}));
  await rejected(a.approve());
  assert.equal(await c.stage(),0n);
  assert.equal(await provider.getBalance(c.target),0n);
});

test('Atšaukimas ir visa grąža',async t=>{
  const {a,b,c,x,client,provider} = await setup(t);
  await ok(a.fund({value:price}));
  await rejected(x.cancel());
  await ok(a.cancel());
  await rejected(b.accept());
  await rejected(b.withdraw());
  await rejected(a.cancel());
  assert.equal(await c.stage(),6n);
  assert.equal(await c.credit(client.address),price);
  await ok(a.withdraw());
  await rejected(a.withdraw());
  assert.equal(await provider.getBalance(c.target),0n);
});

test('Privaloma veiksmų tvarka ir turinys',async t=>{
  const {a,b,c,x} = await setup(t);
  await rejected(b.submit('x'));
  await ok(a.fund({value:price}));
  await rejected(a.fund({value:price}));
  await ok(b.accept());
  await rejected(a.cancel());
  await rejected(b.accept());
  await rejected(x.submit('svetimas'));
  await rejected(b.submit(''));
  await rejected(b.submit('x'.repeat(201)));
  await rejected(a.refundLate());
  assert.equal(await c.stage(),2n);
  assert.equal(await c.delivery(),'');
});

test('Ginčo sprendimas ir 65/35 dalybos',async t=>{
  const {a,b,c,j,x,client,worker,provider} = await setup(t);
  await ok(a.fund({value:price}));
  await ok(b.accept());
  await ok(b.submit('Maketas'));
  await rejected(x.approve());
  await rejected(a.dispute(''));
  await rejected(b.claimLate());
  await ok(a.dispute('Trūksta meniu'));
  await rejected(a.approve());
  await rejected(x.resolve(100));
  await rejected(j.resolve(101));
  assert.equal(await c.stage(),4n);
  assert.equal(await c.credit(worker.address),0n);
  await ok(j.resolve(65));
  await rejected(j.resolve(65));
  await rejected(j.withdraw());
  assert.equal(await c.credit(worker.address),price*65n/100n);
  assert.equal(await c.credit(client.address),price*35n/100n);
  await ok(a.withdraw());
  await ok(b.withdraw());
  assert.equal(await provider.getBalance(c.target),0n);
});

async function advance(rpc,seconds) {
  await rpc.request({method:'evm_increaseTime',params:[seconds]});
  await rpc.request({method:'evm_mine',params:[]});
}

test('Praleidus 3 dienas lėšos grįžta užsakovui',async t=>{
  const {a,b,c,rpc,client} = await setup(t);
  await ok(a.fund({value:price}));
  await ok(b.accept());
  await advance(rpc,3*86400+1);
  await rejected(b.submit('Per vėlu'));
  await ok(a.refundLate());
  assert.equal(await c.credit(client.address),price);
});

test('Po 2 dienų be atsako atlygis priklauso vykdytojui',async t=>{
  const {a,b,c,rpc,worker} = await setup(t);
  await ok(a.fund({value:price}));
  await ok(b.accept());
  await ok(b.submit('Maketas'));
  await advance(rpc,2*86400+1);
  await rejected(a.dispute('Per vėlu'));
  await ok(b.claimLate());
  assert.equal(await c.credit(worker.address),price);
});
