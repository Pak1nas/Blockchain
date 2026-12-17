#ifndef BLOCK_H
#define BLOCK_H

#include <string>
#include <vector>
#include <cstdint>
#include "transaction.h"

struct Block {

    std::string prev_hash;

    uint64_t timestamp;

    int version;

    std::string tx_root;

    uint64_t nonce;

    int difficulty;

    std::vector<Transaction> transactions;

    std::string hash;

};

std::string calculateTxRoot(
    const std::vector<Transaction>& transactions
);

std::string serializeBlock(const Block& block);

std::string calculateBlockHash(const Block& block);

Block createGenesisBlock();

bool isValidProofOfWork(const Block& block);

bool mineBlock(Block& block);

void printBlock(const Block& block, int height);
#endif
#ifndef BLOCK_H
#define BLOCK_H

#include <string>
#include <vector>
#include <cstdint>
#include "transaction.h"

struct Block {

    std::string prev_hash;

    uint64_t timestamp;

    int version;

    std::string tx_root;

    uint64_t nonce;

    int difficulty;

    std::vector<Transaction> transactions;

    std::string hash;

};

std::string calculateTxRoot(
    const std::vector<Transaction>& transactions
);

std::string serializeBlock(const Block& block);

std::string calculateBlockHash(const Block& block);

Block createGenesisBlock();

bool isValidProofOfWork(const Block& block);

bool mineBlock(Block& block);

void printBlock(const Block& block, int height);
#endif
