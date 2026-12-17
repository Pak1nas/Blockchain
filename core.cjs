const fs = require('node:fs');
const solc = require('solc');
const {ethers} = require('ethers');
const ganache = require('ganache');

const price = ethers.parseEther('0.12');
const title = 'Mobiliosios programėlės dizainas';
const options = {
  chain: {chainId: 31337, networkId: 31337, hardfork: 'shanghai'},
  wallet: {totalAccounts: 5}, logging: {quiet: true}
};

function compile() {
  const input = {
    language: 'Solidity',
    sources: {'TaskPort.sol': {content: fs.readFileSync('contracts/TaskPort.sol','utf8')}},
    settings: {evmVersion:'shanghai',optimizer:{enabled:true,runs:200},
      outputSelection:{'*':{'*':['abi','evm.bytecode.object']}}}
  };
  const out = JSON.parse(solc.compile(JSON.stringify(input)));
  for (const e of out.errors || []) if(e.severity === 'error') throw Error(e.formattedMessage);
  return out.contracts['TaskPort.sol'].TaskPort;
}
const artifact = compile();

async function deploy(rpc, addresses) {
  const provider = new ethers.BrowserProvider(rpc, 'any', {cacheTimeout:-1});
  provider.pollingInterval = 60;
  const signers = await provider.listAccounts();
  const [owner, client, worker, judge, other] = signers;
  const roles = addresses || [client.address,worker.address,judge.address];
  if(addresses) {
    for(const to of roles) {
      const transfer = await owner.sendTransaction({to,value:ethers.parseEther('10')});
      await transfer.wait();
    }
  }
  const factory = new ethers.ContractFactory(artifact.abi,artifact.evm.bytecode.object,owner);
  const contract = await factory.deploy(...roles,title,price);
  await contract.waitForDeployment();
  return {contract,provider,client,worker,judge,other,roles,factory};
}
module.exports = {ganache,options,price,deploy,artifact};
