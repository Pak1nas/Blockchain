#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef FULL_LIBBITCOIN
#include <bitcoin/system/math/hash.hpp>
#else
#include "libsrc/sha256.h"
#endif
using namespace std;
using Hash = array<uint8_t,32>;

int digit(char c){
    if(c >= '0' && c <= '9') return c-'0';
    if(c >= 'a' && c <= 'f') return c-'a'+10;
    if(c >= 'A' && c <= 'F') return c-'A'+10;
    throw invalid_argument("Blogas hex simbolis");
}

Hash decode(const string& id){
    if(id.size()!=64) throw invalid_argument("Reikia 64 hex simboliu");
    Hash bytes;
    for(int i=0;i<32;i++)
        bytes[31-i] = digit(id[2*i])*16 + digit(id[2*i+1]);
    return bytes;
}

Hash parent(const Hash& left,const Hash& right){
    vector<uint8_t> data(left.begin(),left.end());
    data.insert(data.end(),right.begin(),right.end());
#ifdef FULL_LIBBITCOIN
    return libbitcoin::bitcoin_hash(data);
#else
    Hash first,second;
    SHA256_(data.data(),64,first.data());
    SHA256_(first.data(),32,second.data());
    return second;
#endif
}

Hash create_merkle(vector<Hash> level){
    if(level.empty()) throw invalid_argument("Tuscias blokas");
    while(level.size()>1){
        if(level.size()%2) level.push_back(level.back());
        vector<Hash> next;
        for(size_t i=0;i<level.size();i+=2)
            next.push_back(parent(level[i],level[i+1]));
        level=next;
    }
    return level[0];
}

int main(){
    try{
        string id;
        vector<Hash> leaves;
        while(cin>>id) leaves.push_back(decode(id));
        Hash root=create_merkle(leaves);
        string digits="0123456789abcdef";
        for(int i=31;i>=0;i--)
            cout<<digits[root[i]/16]<<digits[root[i]%16];
        cout<<endl;
    }
    catch(const exception& e){
        cerr<<e.what()<<endl;
        return 1;
    }
}
