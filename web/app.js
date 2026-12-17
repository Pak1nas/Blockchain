import {BrowserProvider,JsonRpcProvider,Contract,formatEther} from '/ethers.js';

const $ = id=>document.getElementById(id);
const config = await (await fetch('/deployment.json')).json();
const wallet = window.ethereum;
const local = new JsonRpcProvider('http://127.0.0.1:8545',31337,{cacheTimeout:-1});
local.pollingInterval=350;
const read = new Contract(config.address,config.abi,local);
const roles = ['Užsakovas','Vykdytojas','Tarpininkas'];
const stages = ['Laukia mokėjimo','Atlygis rezervuotas','Darbas vyksta','Laukia peržiūros','Ginčas','Užbaigta','Atšaukta'];
const hints = [
 'Užsakovas gali rezervuoti visą atlygį sutartyje.',
 'Vykdytojas gali priimti darbą. Iki tol užsakovas gali atšaukti užsakymą.',
 'Vykdytojas turi tris paras pateikti darbo rezultatą.',
 'Užsakovas gali patvirtinti rezultatą arba pradėti ginčą.',
 'Tarpininkas nustato vykdytojo dalį. Likutis grąžinamas užsakovui.',
 'Atlygis paskirstytas. Kiekvienas dalyvis gali atsiimti savo dalį.',
 'Užsakymas atšauktas. Pinigai skirti užsakovui.'
];
let busy=false;
let sequence=0;
$('address').textContent=config.address;
function message(text,error=false){
  $('status').textContent=text;
  $('status').className=error?'error':'';
}
function add(parent,tag,text){
  const element=document.createElement(tag);
  element.textContent=text;
  parent.append(element);
  return element;
}
function eth(value){return formatEther(value).replace(/\.0$/,'')+' ETH';}
function short(a){return a.slice(0,6)+'…'+a.slice(-4);}
function ask(method,params=[]){return wallet.request({method,params});}
function errorText(e){
  if(e.code===4001 || e.code==='ACTION_REJECTED') return 'Veiksmas atšauktas piniginėje.';
  if(e.code==='TIMEOUT') return 'Patvirtinimas užtruko. Prieš kartodamas patikrink piniginės istoriją ir atnaujink būseną.';
  if(e.code==='INSUFFICIENT_FUNDS') return 'Šiai paskyrai trūksta vietinio ETH. Patikrink įvestus adresus.';
  if(e.code==='CALL_EXCEPTION') return 'Sutartis atmetė veiksmą. Patikrink teises, terminą ir duomenis.';
  return e.shortMessage || e.message || 'Nepavyko pasiekti piniginės.';
}

async function connect(){
  try{
    if(!wallet) throw Error('Naršyklėje įjunk MetaMask plėtinį ir atnaujink puslapį.');
    await ask('eth_requestAccounts');
    if(Number(await ask('eth_chainId'))!==31337){
      try{await ask('wallet_switchEthereumChain',[{chainId:'0x7a69'}]);}
      catch(e){
        if(e.code!==4902) throw e;
        await ask('wallet_addEthereumChain',[{chainId:'0x7a69',chainName:'TaskPort Local',
          rpcUrls:['http://127.0.0.1:8545'],nativeCurrency:{name:'Ether',symbol:'ETH',decimals:18}}]);
      }
    }
    message('');
    await refresh();
  }catch(e){message(errorText(e),true);}
}

function textArgument(input){
  const value=input.value.trim();
  if(!value) throw Error('Įrašyk tekstą prieš patvirtindamas veiksmą.');
  if(new TextEncoder().encode(value).length>200) throw Error('Tekstas viršija 200 UTF-8 baitų.');
  return [value];
}
function percentArgument(input){
  if(!/^([0-9]{1,2}|100)$/.test(input.value)) throw Error('Įvesk sveiką procentą nuo 0 iki 100.');
  return [Number(input.value)];
}

async function send(account,method,args){
  if(busy) return;
  let values;
  try{values=args();}catch(e){message(e.message,true);return;}
  busy=true;
  $('actions').querySelectorAll('button').forEach(b=>b.disabled=true);
  try{
    const provider=new BrowserProvider(wallet);
    provider.pollingInterval=350;
    if(Number(await ask('eth_chainId'))!==31337) throw Error('Pasirink vietinį tinklą.');
    const signer=await provider.getSigner(account);
    if((await ask('eth_accounts'))[0]?.toLowerCase()!==account.toLowerCase())
      throw Error('Pasikeitė paskyra. Patikrink aktyvų adresą.');
    if(await provider.getCode(config.address)==='0x') throw Error('Šiame tinkle sutarties nėra. Perkrauk puslapį.');
    message('Patvirtink veiksmą MetaMask piniginėje…');
    const tx=await read.connect(signer)[method](...values);
    message('Išsiųsta. Laukiama patvirtinimo… '+short(tx.hash));
    const receipt=await local.waitForTransaction(tx.hash,1,60000);
    if(!receipt || receipt.status!==1) throw Error('Transakcija neįvykdyta.');
    message('Patvirtinta · blokas '+receipt.blockNumber+' · '+receipt.gasUsed+' gas');
  }catch(e){message(errorText(e),true);}
  finally{busy=false;await refresh();}
}

function drawActions(s,role,account,credit,price,late){
  const fields=$('fields');
  const box=$('actions');
  fields.replaceChildren();
  box.replaceChildren();
  function button(label,method,args=()=>[],secondary=false){
    const btn=add(box,'button',label);
    btn.className=secondary?'secondary':'';
    btn.disabled=busy;
    btn.onclick=()=>send(account,method,args);
  }
  function field(label,placeholder){
    const input=add(add(fields,'label',label),'input','');
    input.placeholder=placeholder;
    if(s!==4){
      const size=add(fields,'small','0 / 200 baitų');
      input.oninput=()=>{size.textContent=new TextEncoder().encode(input.value.trim()).length+' / 200 baitų';};
    }
    return input;
  }
  if(role===0 && s===0) button('Rezervuoti '+eth(price),'fund',()=>[{value:price}]);
  if(role===0 && s===1) button('Atšaukti užsakymą','cancel');
  if(role===1 && s===1) button('Priimti darbą','accept');
  if(role===1 && s===2 && !late){
    const input=field('Rezultato žyma','Pvz., Maketas v1');
    button('Pateikti darbą','submit',()=>textArgument(input));
  }
  if(role===0 && s===2 && late) button('Susigrąžinti atlygį','refundLate');
  if(role===0 && s===3){
    button('Patvirtinti darbą','approve');
    if(!late){
      const input=field('Priežastis, jei pradedi ginčą','Pvz., Trūksta meniu');
      button('Pradėti ginčą','dispute',()=>textArgument(input),true);
    }
  }
  if(role===1 && s===3 && late) button('Paskirti sau atlygį','claimLate');
  if(s===4 && late && (role===0 || role===1))
    button('Padalyti po lygiai','closeDispute');
  if(role===2 && s===4 && !late){
    const input=field('Vykdytojo dalis procentais (0–100)','65');
    input.type='number'; input.min=0; input.max=100;
    button('Paskirstyti atlygį','resolve',()=>percentArgument(input));
  }
  if(credit>0n) button('Atsiimti '+eth(credit),'withdraw');
}

async function refresh(){
  const update=++sequence;
  try{
    const [account]=wallet?await ask('eth_accounts'):[];
    const chain=wallet?Number(await ask('eth_chainId')):null;
    const valid=chain===31337;
    const [title,price,stage,deadline,proof,note,client,worker,judge,balance,credit,block]=await Promise.all([
      read.title(),read.price(),read.stage(),read.deadline(),read.delivery(),read.reason(),
      read.client(),read.worker(),read.judge(),local.getBalance(config.address),
      account && valid?read.credit(account):0n,local.getBlock('latest')
    ]);
    if(update!==sequence) return;
    const users=[client,worker,judge];
    const role=account && valid?users.findIndex(a=>a.toLowerCase()===account.toLowerCase()):-1;
    const s=Number(stage);
    const late=deadline>0n && Math.max(block.timestamp,Date.now()/1000)>=Number(deadline);
    $('connect').textContent=account?(valid?short(account):'Keisti tinklą'):'Prijungti MetaMask';
    $('connect').title=account||'';
    $('network').textContent=wallet && !valid?'Netinkamas tinklas · '+chain:'Vietinis tinklas · 31337';
    $('network').className=wallet && !valid?'bad':'';
    $('role').textContent=roles[role]||'Stebėtojas';
    $('stage').textContent=stages[s];
    $('title').textContent=title;
    $('price').textContent=eth(price);
    $('balance').textContent=eth(balance);
    $('credit').textContent=eth(credit);
    $('heading').textContent=role<0?'Užsakymo apžvalga':'Tavo veiksmai';
    let hint=hints[s];
    if(late && s===2) hint='Terminas baigėsi. Užsakovas gali susigrąžinti lėšas.';
    if(late && s===3) hint='Peržiūros laikas baigėsi. Vykdytojas gali pasiimti atlygį.';
    if(s===4 && late) hint='Tarpininko terminas baigėsi. Užsakovas arba vykdytojas gali padalyti atlygį po lygiai.';
    if(balance===0n && s>=5) hint='Visos lėšos išmokėtos.';
    if(!account) hint='Prijunk MetaMask, kad galėtum atlikti veiksmus.';
    else if(!valid) hint='Piniginėje pasirink TaskPort Local. Čia rodomi vietinės sutarties duomenys.';
    else if(role<0) hint='Ši paskyra neturi dalyvio teisių. Pasirink vieną iš žemiau nurodytų adresų.';
    $('hint').textContent=hint;
    drawActions(s,role,account,credit,price,late);
    $('actors').replaceChildren();
    users.forEach((address,i)=>{
      const row=add($('actors'),'div',''); row.className='actor';
      const name=add(row,'span',roles[i]);
      if(i===role) add(name,'small','Tu');
      add(row,'code',address);
    });
    const steps=['Rezervuoti atlygį','Priimti darbą','Pateikti rezultatą','Peržiūrėti darbą'];
    if(note) steps.push('Išspręsti ginčą');
    if(s===6) steps.splice(1,steps.length,'Atšaukta');
    steps.push('Atsiimti lėšas');
    const current=s>=5?steps.length-(balance>0n?1:0):s;
    $('progress').replaceChildren();
    steps.forEach((name,i)=>{
      const item=add($('progress'),'li','');
      item.className=i<current?'done':i===current?'active':'';
      add(item,'span',i<current?'✓':i+1);
      item.append(name);
    });
    $('details').replaceChildren();
    if(deadline) add($('details'),'p','Terminas · '+new Date(Number(deadline)*1000).toLocaleString('lt-LT'));
    if(proof) add($('details'),'p','Rezultatas · '+proof);
    if(note) add($('details'),'p','Ginčas · '+note);
  }catch(e){
    $('actions').replaceChildren();
    message('Nepavyko atnaujinti duomenų. Patikrink vietinį mazgą ir perkrauk puslapį. '+errorText(e),true);
  }
}
$('connect').onclick=connect;
$('refresh').onclick=()=>{message('');refresh();};
wallet?.on('accountsChanged',()=>{message(''); refresh();});
wallet?.on('chainChanged',()=>{message(''); refresh();});
refresh();
