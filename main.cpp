#include "chain.h"
#include <iostream>
#include <algorithm>
#include <random>
#include <chrono>

using namespace std;

int64_t sumBalance(const vector<User>& users){

    int64_t sum = 0;

    for(const User& user : users)
        sum += user.balance;

    return sum;
}

void showBlock(const Block& block, int height, double seconds){

    cout << "\nBlokas: " << height << endl;
    cout << "Transakcijos: " << block.transactions.size() << endl;
    cout << "Prev hash: " << block.prev_hash << endl;
    cout << "Tx root: " << block.tx_root << endl;
    cout << "Hash: " << calculateBlockHash(block) << endl;
    cout << "Difficulty: " << block.difficulty << endl;
    cout << "Nonce: " << block.nonce << endl;
    cout << "Laimetojo bandymai: " << block.nonce + 1 << endl;
    cout << "Visu kandidatu kasimo laikas: " << seconds << " s" << endl;
}

int main(){

    auto start = chrono::steady_clock::now();
    State state;
    state.users = generateUsers(1000);
    saveUsers(state.users);
    int64_t initial = sumBalance(state.users);

    vector<Transaction> pool = generateTransactions(state.users, 10000);
    saveTransactions(pool);
    size_t count = pool.size();
    pool = createPool(pool, state);
    size_t rejected = count - pool.size();

    vector<Block> chain;
    chain.push_back(createGenesis());
    mt19937 gen(12345);

    while(!pool.empty()){

        vector<Block> candidates = createCandidates(chain.back(), pool, state, gen);
        if(candidates[0].transactions.empty())
            break;

        vector<int> attempts;
        auto miningStart = chrono::steady_clock::now();
        int winner = findWinner(candidates, attempts);
        chrono::duration<double> elapsed = chrono::steady_clock::now() - miningStart;

        cout << "Kandidatu bandymai: ";
        for(int number : attempts)
            cout << number << " ";
        cout << endl;

        if(winner == -1){
            cout << "Pasiekta kasimo riba" << endl;
            break;
        }

        cout << "Laimejo kandidatas: " << winner + 1 << endl;
        Block block = candidates[winner];

        if(!acceptBlock(block, chain, state)){
            cout << "Netinkamas blokas" << endl;
            return 1;
        }

        showBlock(block, chain.size() - 1, elapsed.count());

        vector<Transaction> remaining;

        for(const Transaction& tx : pool){
            if(!state.ids.count(tx.transaction_id))
                remaining.push_back(tx);
        }

        pool = remaining;
    }

    for(const Transaction& tx : pool){
        State temp = state;
        string reason = pay(tx, temp);
        if(reason == "")
            reason = "Pasiekta kasimo riba";

        cout << "Liko " << tx.sequence << ": " << reason << endl;
    }

    int64_t finalSum = sumBalance(state.users);
    chrono::duration<double> time = chrono::steady_clock::now() - start;

    cout << "\nVartotojai: " << state.users.size() << endl;
    cout << "Transakcijos: " << count << endl;
    cout << "Priimta bloku: " << chain.size() - 1 << endl;
    cout << "Itraukta: " << state.ids.size() << endl;
    cout << "Atmesta: " << rejected << endl;
    cout << "Liko: " << pool.size() << endl;
    cout << "Pradine suma: " << initial << endl;
    cout << "Galutine suma: " << finalSum << endl;
    cout << "Laikas: " << time.count() << " s" << endl;

    if(initial != finalSum || state.ids.size() + pool.size() + rejected != count)
        return 1;

    return 0;
}

