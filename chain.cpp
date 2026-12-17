#include "chain.h"
#include <iostream>
#include <algorithm>

using namespace std;

int findUser(const vector<User>& users, const string& key){

    for(int i = 0; i < (int)users.size(); i++){
        if(users[i].public_key == key)
            return i;
    }

    return -1;
}

string checkTransaction(const Transaction& tx, const State& state){

    int from = findUser(state.users, tx.sender);
    int to = findUser(state.users, tx.receiver);

    if(from == -1 || to == -1)
        return "Nezinomas vartotojas";

    if(from == to)
        return "Tas pats vartotojas";

    if(tx.amount <= 0)
        return "Bloga suma";

    if(tx.transaction_id != calculateTransactionID(tx))
        return "Blogas ID";

    if(state.ids.count(tx.transaction_id))
        return "Pakartotas ID";

    if(tx.sequence == 0)
        return "Blogas numeris";

    return "";
}

vector<Transaction> createPool(const vector<Transaction>& transactions, const State& state){

    vector<Transaction> pool;
    set<string> ids;
    set<uint64_t> numbers;

    for(const Transaction& tx : transactions){
        string error = checkTransaction(tx, state);

        if(ids.count(tx.transaction_id))
            error = "Pakartotas ID";
        else if(numbers.count(tx.sequence))
            error = "Pakartotas numeris";

        if(error != ""){
            cout << "Atmesta " << tx.sequence << ": " << error << endl;
            continue;
        }

        ids.insert(tx.transaction_id);
        numbers.insert(tx.sequence);
        pool.push_back(tx);
    }

    return pool;
}

string pay(const Transaction& tx, State& state){

    string error = checkTransaction(tx, state);
    if(error != "")
        return error;

    int from = findUser(state.users, tx.sender);
    int to = findUser(state.users, tx.receiver);

    if(state.users[from].balance < tx.amount)
        return "Nepakanka lesu";

    if(state.users[to].balance > INT64_MAX - tx.amount)
        return "Perpildymas";

    state.users[from].balance -= tx.amount;
    state.users[to].balance += tx.amount;
    state.ids.insert(tx.transaction_id);

    return "";
}

Block createBlock(const Block& previous, const vector<Transaction>& pool,
                  const State& state){

    State temp = state;
    Block block;
    block.prev_hash = calculateBlockHash(previous);
    block.timestamp = previous.timestamp + 1;

    for(const Transaction& tx : pool){

        if(pay(tx, temp) == "")
            block.transactions.push_back(tx);

        if(block.transactions.size() == 100)
            break;
    }

    block.tx_root = calculateRoot(block.transactions);
    return block;
}

bool acceptBlock(const Block& block, vector<Block>& chain, State& state){

    if(chain.empty() || block.prev_hash != calculateBlockHash(chain.back()))
        return false;

    if(block.version != 1 || block.difficulty != 3 || !checkPow(block))
        return false;

    if(block.transactions.empty() || block.transactions.size() > 100)
        return false;

    if(block.tx_root.empty() || block.tx_root != calculateRoot(block.transactions))
        return false;

    State temp = state;

    for(const Transaction& tx : block.transactions){
        if(pay(tx, temp) != "")
            return false;
    }

    chain.push_back(block);
    state = temp;
    return true;
}

vector<Block> createCandidates(const Block& previous, vector<Transaction> pool, const State& state, mt19937& gen){

    vector<Block> candidates;

    for(int i = 0; i < 5; i++){
        shuffle(pool.begin(), pool.end(), gen);
        Block block = createBlock(previous, pool, state);
        candidates.push_back(block);
    }

    return candidates;
}

int findWinner(vector<Block>& candidates, vector<int>& attempts){

    if(candidates.size() != 5)
        return -1;

    attempts.assign(candidates.size(), 0);
    int budget = 500;
    int total = 0;

    while(total < 1000000){

        for(int i = 0; i < (int)candidates.size(); i++){

            Block& block = candidates[i];

            for(int j = 0; j < budget; j++){

                if(total == 1000000)
                    return -1;

                attempts[i]++;
                total++;

                if(checkPow(block))
                    return i;

                block.nonce++;
            }
        }

        budget *= 2;
    }

    return -1;
}
