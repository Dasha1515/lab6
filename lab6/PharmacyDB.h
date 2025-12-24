#ifndef PHARMACYDB_H
#define PHARMACYDB_H

#include <string>
#include <libpq-fe.h>

using namespace std;

class PharmacyDB {
private:
    PGconn* conn;
    
public:
    PharmacyDB(const string& connStr);
    ~PharmacyDB();
    
    bool isConnected() const;
    void executeQuery(const string& query);
    void executeQueryNoPrint(const string& query);
    void initializeDatabase();
    void showMenu();
    void run();
    void printFormattedResult(PGresult* res);
    
private:
    void printResult(PGresult* res);
    void createTables();
    void insertSampleData();
    void executeComplexQuery(int queryType);
    void showSimpleQueriesMenu();
    void showComplexQueriesMenu();
};

#endif
