#include "block.h"
#include "hash.h"

using namespace std;

int hexValue(char c){

    if(c >= '0' && c <= '9')
        return c - '0';

    return c - 'A' + 10;
}

string toBytes(const string& hex){

    string bytes;
    bytes.reserve(hex.size() / 2);

    for(size_t i = 0; i < hex.size(); i += 2){
        int value = hexValue(hex[i]) * 16 + hexValue(hex[i + 1]);
        bytes += char(value);
    }

    return bytes;
}

string calculateRoot(const vector<Transaction>& transactions){

    if(transactions.empty())
        return generateHash("");

    vector<string> level;
    for(const Transaction& tx : transactions){
        if(tx.transaction_id.size() != 64)
            return "";
        if(tx.transaction_id.find_first_not_of("0123456789ABCDEF") != string::npos)
            return "";
        level.push_back(tx.transaction_id);
    }

    while(level.size() > 1){

        if(level.size() % 2 == 1)
            level.push_back(level.back());

        vector<string> nextLevel;

        for(size_t i = 0; i < level.size(); i += 2){
            string left = toBytes(level[i]);
            string right = toBytes(level[i + 1]);
            nextLevel.push_back(generateHash(left + right));
        }

        level = nextLevel;
    }

    return level[0];
}

string calculateBlockHash(const Block& block){

    string duom = block.prev_hash + "|" + to_string(block.timestamp) + "|" + to_string(block.version) + "|" + block.tx_root + "|" + to_string(block.nonce) + "|" + to_string(block.difficulty);

    return generateHash(duom);
}

Block createGenesis(){

    Block block;
    block.prev_hash = string(64, '0');
    block.tx_root = calculateRoot(block.transactions);
    block.difficulty = 0;

    return block;
}

bool checkPow(const Block& block){

    if(block.difficulty != 3){
        return false;
    }

    string hash = calculateBlockHash(block);

    return hash.substr(0, 3) == "000";
}

bool mineBlock(Block& block){

    for(block.nonce = 0; block.nonce < 1000000; block.nonce++){

        if(checkPow(block)){
            return true;
        }
    }

    return false;
}

