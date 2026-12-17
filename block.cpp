#include <iostream>
#include "user.h"
#include "hash.h"
#include "transaction.h"

using namespace std;

int main(){

    vector<User> users = generateUsers(1000);

    saveUsers(users);

    int64_t totalBalance = 0;

    for(const User& user : users){
        totalBalance += user.balance;
    }

    cout << "Vartotoju skaicius: " << users.size() << endl;

    cout << "Pradine lesu suma: " << totalBalance << endl;

    cout << "Generuojamos transakcijos..." << endl;

    vector<Transaction> transactions =
        generateTransactions(users, 10000);

    saveTransactions(transactions);

    cout << "Transakciju skaicius: " << transactions.size() << endl;

    return 0;
}
