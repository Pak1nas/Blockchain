#include "chain.h"
#include <iostream>
#include <cassert>

using namespace std;

int main(){

    State state;
    state.users = {{"Jonas","A",100}, {"Ona","B",100}, {"Tomas","C",100}};

    Transaction first = {"A","B",70,1,""};
    Transaction second = {"A","C",60,2,""};
    first.transaction_id = calculateTransactionID(first);
    second.transaction_id = calculateTransactionID(second);
    assert(first.transaction_id == calculateTransactionID(first));

    vector<Block> chain;
    chain.push_back(createGenesis());

    Block block = createBlock(chain[0], {first, first, second}, state);
    assert(block.transactions.size() == 1);
    assert(state.users[0].balance == 100);

    if(!mineBlock(block))
        return 1;

    string hash = calculateBlockHash(block);
    assert(hash == calculateBlockHash(block));
    assert(hash.substr(0,3) == "000");

    Block bad = block;
    bad.transactions[0].amount = 50;
    assert(!acceptBlock(bad, chain, state));
    assert(chain.size() == 1 && state.ids.empty());

    if(!acceptBlock(block, chain, state))
        return 1;

    assert(state.users[0].balance == 30);
    assert(state.users[1].balance == 170);
    assert(state.users[2].balance == 100);
    assert(pay(first, state) == "Pakartotas ID");
    assert(pay(second, state) == "Nepakanka lesu");

    cout << "A = 30, B = 170, C = 100. Testai OK" << endl;
}
