#include "PharmacyDB.h"
#include <iostream>
#include <string>

using namespace std;

int main() {
    //строка подключения к базе данных
    string connStr = "dbname=pharmacy_network user=postgres password=password host=localhost port=5432";
    
    PharmacyDB db(connStr);
    
    //проверка подключения к базе данных
    if (!db.isConnected()) {
        return 1;
    }
    
    //инициализация базы данных
    db.initializeDatabase();
    
    //запуск основного цикла приложения
    db.run();
    
    return 0;
}
