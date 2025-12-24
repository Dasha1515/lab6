#ifndef COMPLEXQUERIES_H
#define COMPLEXQUERIES_H

#include <string>

using namespace std;

class ComplexQueries {
public:
    static string monthlySalesReport();
    static string pharmacyPerformanceComparison();
    static string supplierEfficiencyReport();
    static string employeeSalesAnalysis();
    static string categoryProfitability();
    static string expirationRiskReport();
    static string customerBehaviorAnalysis();
    static string inventoryTurnover();
    
    //поиск лекарств по симптомам
    static string findMedicineBySymptoms();
    //сводка продаж за сегодня
    static string dailySalesSummary();
};

#endif
