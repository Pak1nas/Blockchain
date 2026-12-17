#include "block.h"
#include "hash.h"

using namespace std;

string calculateRoot(const vector<Transaction>& transactions){

    string ids;

    for(const Transaction& tx : transactions){
        ids += tx.transaction_id;
    }

    return generateHash(ids);
}

string calculateBlockHash(const Block& block){

    string duom = block.prev_hash + "|" +
                  to_string(block.timestamp) + "|" +
                  to_string(block.version) + "|" +
                  block.tx_root + "|" +
                  to_string(block.nonce) + "|" +
                  to_string(block.difficulty);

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
