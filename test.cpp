#include "chain.h"
#include "hash.h"
#include <iostream>
#include <cassert>

#ifdef NDEBUG
#error Testus kompiliuokite be -DNDEBUG
#endif

using namespace std;

Transaction payment(string receiver, int64_t amount, uint64_t number){

    Transaction tx = {"A",receiver,amount,number,""};
    tx.transaction_id = calculateTransactionID(tx);
    return tx;
}

void testRoot(){

    // Zinomi baitai leidzia tikrinti medi be programos hex dekoderio.
    Transaction a, b, c, d, e;
    a.transaction_id = string(64,'0');
    b.transaction_id = string(64,'1');
    c.transaction_id = string(64,'2');
    d.transaction_id = string(64,'3');
    e.transaction_id = string(64,'4');

    string zero(32,0), one(32,17), two(32,34), three(32,51), four(32,68);
    assert(calculateRoot({}) == generateHash(""));
    assert(calculateRoot({a}) == a.transaction_id);
    assert(calculateRoot({a,b}) == generateHash(zero + one));

    Transaction ab, cc, cd, ee;
    ab.transaction_id = generateHash(zero + one);
    cc.transaction_id = generateHash(two + two);
    cd.transaction_id = generateHash(two + three);
    ee.transaction_id = generateHash(four + four);

    assert(calculateRoot({a,b,c}) == calculateRoot({ab,cc}));
    assert(calculateRoot({a,b,c,d,e}) == calculateRoot({ab,cd,ee}));

    Transaction x = payment("B",70,1);
    Transaction y = payment("C",60,2);
    assert(calculateRoot({x,y}) != calculateRoot({y,x}));
    assert(calculateRoot({x,y}) != calculateRoot({payment("B",71,1),y}));
    cout << "Merkle 1, 2, 3, 5, turinys ir tvarka OK" << endl;
}

void testPool(State state){

    Transaction a = payment("B",70,1);
    Transaction b = payment("C",60,2);
    Transaction bad = a;
    bad.amount = 5;

    vector<Transaction> pool = createPool({a,a,b}, state);
    assert(pool.size() == 2);
    assert(createPool({bad, payment("Z",10,3), payment("A",10,4),
                       payment("B",0,5), payment("B",-1,6)}, state).empty());

    assert(pay(a,state) == "");
    assert(state.users[0].balance == 30 && state.users[1].balance == 170);
    assert(pay(b,state) == "Nepakanka lesu");
    assert(createPool({a},state).empty());
    state.users[2].balance = INT64_MAX;
    assert(pay(payment("C",1,7),state) == "Perpildymas");
    cout << "Fondas, balansai ir perpildymas OK" << endl;
}

void testBlocks(State state){

    vector<Block> chain = {createGenesis()};
    Transaction a = payment("B",70,1);
    Transaction b = payment("C",60,2);

    Block block = createBlock(chain[0], {a,b}, state);
    assert(block.transactions.size() == 1);
    assert(mineBlock(block));

    Block bad = block;
    bad.transactions[0].amount++;
    assert(!acceptBlock(bad,chain,state));
    bad = block;
    bad.prev_hash = string(64,'0');
    assert(mineBlock(bad));
    assert(!acceptBlock(bad,chain,state));
    bad = block;
    bad.tx_root = generateHash("klaida");
    assert(mineBlock(bad));
    assert(!acceptBlock(bad,chain,state));
    bad = block;
    bad.version = 99;
    assert(mineBlock(bad));
    assert(!acceptBlock(bad,chain,state));
    bad = block;
    bad.difficulty = 1;
    assert(!acceptBlock(bad,chain,state));
    bad = block;
    while(checkPow(bad))
        bad.nonce++;
    assert(!acceptBlock(bad,chain,state));

    // Teisingas PoW dar nereiskia, kad uztenka lesu.
    bad = block;
    bad.transactions = {a,b};
    bad.tx_root = calculateRoot(bad.transactions);
    assert(mineBlock(bad));
    assert(!acceptBlock(bad,chain,state));
    bad.transactions = {a,a};
    bad.tx_root = calculateRoot(bad.transactions);
    assert(mineBlock(bad));
    assert(!acceptBlock(bad,chain,state));

    assert(chain.size() == 1 && state.ids.empty());
    for(const User& user : state.users)
        assert(user.balance == 100);

    assert(acceptBlock(block,chain,state));
    assert(state.users[0].balance == 30 && state.users[1].balance == 170);
    assert(state.users[2].balance == 100 && state.ids.size() == 1);
    assert(createBlock(chain.back(),{a},state).transactions.empty());
    cout << "Bloko priemimas ir atmetimas OK" << endl;
}

void testCandidates(State state){

    mt19937 gen(12345);
    vector<Block> chain = {createGenesis()};
    vector<Transaction> pool = {payment("B",70,1), payment("C",60,2)};
    vector<Block> blocks = createCandidates(chain[0],pool,state,gen);
    assert(blocks.size() == 5);

    for(const Block& block : blocks){
        assert(block.transactions.size() == 1);
        assert(block.prev_hash == calculateBlockHash(chain[0]));
    }

    vector<int> attempts;
    int winner = findWinner(blocks,attempts);
    assert(winner >= 0 && winner < 5);
    assert(state.ids.empty() && state.users[0].balance == 100);
    assert(attempts.size() == 5);
    for(int i = 0; i < 5; i++){
        int extra = (i == winner) ? 1 : 0;
        assert(blocks[i].nonce + extra == (uint64_t)attempts[i]);
    }

    assert(acceptBlock(blocks[winner],chain,state));
    assert(chain.size() == 2 && state.ids.size() == 1);
    if(blocks[winner].transactions[0].receiver == "B"){
        assert(state.users[0].balance == 30 && state.users[1].balance == 170);
        assert(state.users[2].balance == 100);
    }
    else{
        assert(state.users[0].balance == 40 && state.users[2].balance == 160);
        assert(state.users[1].balance == 100);
    }
    cout << "Penki kandidatai ir vienas laimetojas OK" << endl;
}

int main(){

    State state;
    state.users = {{"Jonas","A",100}, {"Ona","B",100}, {"Tomas","C",100}};

    testRoot();
    testPool(state);
    testBlocks(state);
    testCandidates(state);

    cout << "Visi testai OK" << endl;
    return 0;
}
