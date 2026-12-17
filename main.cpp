#include "chain.h"
#include <iostream>
#include <algorithm>
#include <random>

using namespace std;

int main(){

    State state;
    state.users = generateUsers(1000);
    saveUsers(state.users);

    vector<Transaction> transactions = generateTransactions(state.users, 10000);
    saveTransactions(transactions);

    mt19937 gen(12345);
    shuffle(transactions.begin(), transactions.end(), gen);

    Block genesis = createGenesis();
    Block block = createBlock(genesis, transactions, state);

    cout << "Atrinkta: " << block.transactions.size() << endl;
    cout << "Tx root: " << block.tx_root << endl;
    cout << "Patvirtinta: " << state.ids.size() << endl;

    return 0;
}
