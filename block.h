#ifndef CHAIN_H
#define CHAIN_H

#include "block.h"
#include <set>
#include <random>

struct State {
    std::vector<User> users;
    std::set<std::string> ids;
};

std::vector<Transaction> createPool(const std::vector<Transaction>& transactions, const State& state);

std::string pay(const Transaction& tx, State& state);

Block createBlock(const Block& previous, const std::vector<Transaction>& pool, const State& state);

bool acceptBlock(const Block& block, std::vector<Block>& chain, State& state);

std::vector<Block> createCandidates(const Block& previous, std::vector<Transaction> pool, const State& state, std::mt19937& gen);

int findWinner(std::vector<Block>& candidates, std::vector<int>& attempts);

#endif

