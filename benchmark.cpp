#include "chain.h"
#include <iostream>
#include <chrono>

using namespace std;

int main(){

    vector<User> users = generateUsers(1000);
    vector<Transaction> tx = generateTransactions(users, 10000);
    vector<Transaction> group(tx.begin(), tx.begin() + 100);
    State state;
    state.users = users;

    // Vienas praejimas per 10000 mokejimu ju generavimo tvarka.
    auto start = chrono::steady_clock::now();
    for(const Transaction& item : tx)
        pay(item, state);
    chrono::duration<double, milli> payments = chrono::steady_clock::now() - start;

    // Tas pats 100 lapu medis skaiciuojamas 1000 kartu.
    string root;
    start = chrono::steady_clock::now();
    for(int i = 0; i < 1000; i++)
        root = calculateRoot(group);
    chrono::duration<double, milli> trees = chrono::steady_clock::now() - start;

    cout << payments.count() << "," << trees.count() << ","
         << state.ids.size() << "," << root << endl;
}
