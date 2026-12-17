#ifndef BLOCK_H
#define BLOCK_H

#include "transaction.h"

struct Block {

    std::string prev_hash;
    uint64_t timestamp = 0;
    int version = 1;
    std::string tx_root;
    uint64_t nonce = 0;
    int difficulty = 3;

    std::vector<Transaction> transactions;
};

std::string calculateRoot(const std::vector<Transaction>& transactions);
std::string calculateBlockHash(const Block& block);
Block createGenesis();

bool mineBlock(Block& block);
bool checkPow(const Block& block);

#endif

