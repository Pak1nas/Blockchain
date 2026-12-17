const {ganache,options,deploy,artifact} = require('./core.cjs');
const {getAddress,ZeroAddress} = require('ethers');
const readline = require('node:readline/promises');
const fs = require('node:fs');
const http = require('node:http');

async function accounts() {
  if(process.argv.includes('--preview')) return;
  const input = readline.createInterface({input:process.stdin,output:process.stdout});
  const list = [];
  console.log('Tik trys skirtingi vieši 0x adresai. Niekada neįvesk privataus rakto.');
  try {
    for(const role of ['Užsakovas','Vykdytojas','Tarpininkas']) {
      const raw = (await input.question(role+' (0x...): ')).trim();
      if(!/^0x[0-9a-fA-F]{40}$/.test(raw)) throw Error('Reikia 42 simbolių viešo adreso.');
      const address = getAddress(raw);
      if(list.includes(address) || address === ZeroAddress) throw Error('Reikia skirtingų adresų.');
      list.push(address);
    }
  } finally { input.close(); }
  return list;
}

async function start() {
  const roles = await accounts();
  const node = ganache.server(options);
  await node.listen(8545,'127.0.0.1');
  const {contract,roles:users} = await deploy(node.provider,roles);
  const config = {address:contract.target,abi:artifact.abi,chainId:31337,roles:users,preview:!roles};
  fs.writeFileSync('deployment.json',JSON.stringify(config,null,2));
  console.log('RPC http://127.0.0.1:8545 | ID 31337 | ETH');
  console.log('Sutartis',contract.target,'\nDalyviai',users);
  if(!fs.existsSync('web/index.html')) return;
  const files = {'/':['web/index.html','text/html'],'/app.js':['web/app.js','text/javascript'],
    '/style.css':['web/style.css','text/css'],'/ethers.js':['node_modules/ethers/dist/ethers.min.js','text/javascript'],
    '/deployment.json':['deployment.json','application/json']};
  const server = http.createServer((req,res)=>{
    const file = files[req.url];
    if(!Array.isArray(file)) {res.writeHead(404);res.end();return;}
    res.writeHead(200,{'Content-Type':file[1]+'; charset=utf-8','Cache-Control':'no-store'});
    res.end(fs.readFileSync(file[0]));
  });
  server.listen(5173,'127.0.0.1',()=>console.log('DApp http://127.0.0.1:5173'));
}
start().catch(e=>{console.error(e.message);process.exit(1);});
