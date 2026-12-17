#include "block.h"
#include "hash.h"

#include <iostream>
#include <ctime>
#include <chrono>
#include <stdexcept>

using namespace std;

string calculateTxRoot(
    const vector<Transaction>& transactions)
{

    string duom;

    for(const Transaction& tx : transactions)
    {

        duom += tx.transaction_id;
    }

    return generateHash(duom);
}

string serializeBlock(const Block& block)
{

    return block.prev_hash + "|" + to_string(block.timestamp) + "|" + to_string(block.version) + "|" + block.tx_root + "|" + to_string(block.nonce) + "|" + to_string(block.difficulty);
}

string calculateBlockHash(const Block& block)
{

    return generateHash(serializeBlock(block));
}

Block createGenesisBlock()
{

    Block genesis;

    genesis.prev_hash = string(64, '0');

    genesis.timestamp = 0;

    genesis.version = 1;

    genesis.transactions = {};

    genesis.tx_root = calculateTxRoot(genesis.transactions);

    genesis.nonce = 0;

    genesis.difficulty = 3;

    genesis.hash = calculateBlockHash(genesis);

    return genesis;
}

bool isValidProofOfWork(const Block& block)
{

    if(block.difficulty < 1 || block.difficulty > 64)
    {
        return false;
    }

    string target(block.difficulty, '0');

    string calculatedHash = calculateBlockHash(block);

    return calculatedHash == block.hash &&  calculatedHash.substr(0, block.difficulty) == target;
}
