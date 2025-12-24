#include "ComplexQueries.h"
#include <string>

using namespace std;

string ComplexQueries::monthlySalesReport() {
    //ежемесячный отчет о продажах с группировкой по аптекам
    return R"(
        SELECT 
            TO_CHAR(DATE_TRUNC('month', s.sale_date), 'YYYY-MM') AS month,
            p.pharmacy_name,
            COUNT(DISTINCT s.sale_id) AS total_sales,
            SUM(s.quantity) AS total_units_sold,
            ROUND(SUM(s.total_price), 2) AS total_revenue,
            ROUND(AVG(s.total_price), 2) AS avg_sale_value,
            MAX(s.total_price) AS max_sale_value,
            COUNT(DISTINCT s.customer_info) AS unique_customers
        FROM sales s
        JOIN pharmacies p ON s.pharmacy_id = p.pharmacy_id
        GROUP BY DATE_TRUNC('month', s.sale_date), p.pharmacy_id, p.pharmacy_name
        ORDER BY month DESC, total_revenue DESC
    )";
}

string ComplexQueries::pharmacyPerformanceComparison() {
    //сравнение эффективности работы аптек с использованием CTE
    return R"(
        WITH pharmacy_stats AS (
            SELECT 
                p.pharmacy_id,
                p.pharmacy_name,
                p.address,
                COUNT(DISTINCT e.employee_id) AS employee_count,
                COUNT(s.sale_id) AS total_sales,
                COALESCE(SUM(s.total_price), 0) AS total_revenue,
                COALESCE(AVG(s.total_price), 0) AS avg_sale_value,
                COUNT(DISTINCT m.medicine_id) AS medicine_variety,
                SUM(m.quantity) AS total_inventory
            FROM pharmacies p
            LEFT JOIN employees e ON p.pharmacy_id = e.pharmacy_id
            LEFT JOIN sales s ON p.pharmacy_id = s.pharmacy_id
            LEFT JOIN medicines m ON p.pharmacy_id = m.pharmacy_id
            GROUP BY p.pharmacy_id, p.pharmacy_name, p.address
        )
        SELECT 
            pharmacy_name,
            address,
            employee_count,
            total_sales,
            ROUND(total_revenue, 2) AS total_revenue,
            ROUND(avg_sale_value, 2) AS avg_sale_value,
            medicine_variety,
            total_inventory,
            ROUND(total_revenue / NULLIF(total_sales, 0), 2) AS revenue_per_sale,
            ROUND(total_revenue / NULLIF(employee_count, 0), 2) AS revenue_per_employee
        FROM pharmacy_stats
        ORDER BY total_revenue DESC
    )";
}

string ComplexQueries::supplierEfficiencyReport() {
    //анализ эффективности поставщиков
    return R"(
        SELECT 
            s.company_name,
            s.contact_person,
            s.phone,
            COUNT(DISTINCT d.delivery_id) AS total_deliveries,
            SUM(d.quantity) AS total_units_supplied,
            ROUND(SUM(d.total_cost), 2) AS total_spent,
            ROUND(AVG(d.unit_price), 2) AS avg_unit_price,
            COUNT(DISTINCT m.medicine_id) AS medicines_supplied,
            COUNT(DISTINCT p.pharmacy_id) AS pharmacies_served,
            MIN(d.delivery_date) AS first_delivery,
            MAX(d.delivery_date) AS last_delivery
        FROM suppliers s
        LEFT JOIN deliveries d ON s.supplier_id = d.supplier_id
        LEFT JOIN medicines m ON s.supplier_id = m.supplier_id
        LEFT JOIN pharmacies p ON d.pharmacy_id = p.pharmacy_id
        GROUP BY s.supplier_id, s.company_name, s.contact_person, s.phone
        ORDER BY total_spent DESC
    )";
}

string ComplexQueries::employeeSalesAnalysis() {
    //анализ продаж по сотрудникам
    return R"(
        SELECT 
            e.full_name,
            p.pharmacy_name,
            e.position,
            e.hire_date,
            COUNT(s.sale_id) AS total_sales,
            SUM(s.quantity) AS total_units_sold,
            ROUND(SUM(s.total_price), 2) AS total_revenue,
            ROUND(AVG(s.total_price), 2) AS avg_sale_value,
            COUNT(DISTINCT s.customer_info) AS unique_customers
        FROM employees e
        JOIN pharmacies p ON e.pharmacy_id = p.pharmacy_id
        LEFT JOIN sales s ON e.employee_id = s.employee_id
        GROUP BY e.employee_id, e.full_name, p.pharmacy_name, e.position, e.hire_date
        ORDER BY total_revenue DESC NULLS LAST
    )";
}

string ComplexQueries::categoryProfitability() {
    //анализ прибыльности по категориям лекарств
    return R"(
        SELECT 
            c.category_name,
            COUNT(DISTINCT m.medicine_id) AS total_medicines,
            SUM(m.quantity) AS total_stock,
            ROUND(SUM(m.quantity * m.price), 2) AS inventory_value,
            COUNT(s.sale_id) AS total_sales,
            SUM(s.quantity) AS units_sold,
            ROUND(SUM(s.total_price), 2) AS revenue_generated,
            ROUND(AVG(m.price), 2) AS avg_price
        FROM categories c
        LEFT JOIN medicines m ON c.category_id = m.category_id
        LEFT JOIN sales s ON m.medicine_id = s.medicine_id
        GROUP BY c.category_id, c.category_name
        ORDER BY revenue_generated DESC NULLS LAST
    )";
}

string ComplexQueries::expirationRiskReport() {
    //отчет о лекарствах с истекающим сроком годности
    return R"(
        SELECT 
            m.name,
            c.category_name,
            p.pharmacy_name,
            m.quantity,
            m.price,
            m.expiration_date,
            (m.expiration_date - CURRENT_DATE) AS days_until_expiry,
            CASE 
                WHEN (m.expiration_date - CURRENT_DATE) <= 30 THEN 'CRITICAL'
                WHEN (m.expiration_date - CURRENT_DATE) <= 90 THEN 'HIGH'
                WHEN (m.expiration_date - CURRENT_DATE) <= 180 THEN 'MEDIUM'
                ELSE 'LOW'
            END AS risk_level,
            ROUND(m.quantity * m.price, 2) AS potential_loss
        FROM medicines m
        JOIN categories c ON m.category_id = c.category_id
        JOIN pharmacies p ON m.pharmacy_id = p.pharmacy_id
        WHERE m.expiration_date BETWEEN CURRENT_DATE AND CURRENT_DATE + 180
        AND m.quantity > 0
        ORDER BY days_until_expiry ASC, potential_loss DESC
    )";
}

string ComplexQueries::customerBehaviorAnalysis() {
    //анализ поведения клиентов с использованием CTE
    return R"(
        WITH customer_summary AS (
            SELECT 
                s.customer_info,
                COUNT(DISTINCT s.sale_id) AS total_purchases,
                SUM(s.quantity) AS total_items_bought,
                SUM(s.total_price) AS total_spent,
                MIN(s.sale_date) AS first_purchase,
                MAX(s.sale_date) AS last_purchase,
                COUNT(DISTINCT p.pharmacy_id) AS pharmacies_visited,
                COUNT(DISTINCT m.category_id) AS categories_purchased
            FROM sales s
            LEFT JOIN pharmacies p ON s.pharmacy_id = p.pharmacy_id
            LEFT JOIN medicines m ON s.medicine_id = m.medicine_id
            WHERE s.customer_info IS NOT NULL AND s.customer_info != ''
            GROUP BY s.customer_info
            HAVING COUNT(s.sale_id) > 1
        )
        SELECT 
            customer_info,
            total_purchases,
            total_items_bought,
            ROUND(total_spent, 2) AS total_spent,
            ROUND(total_spent / total_purchases, 2) AS avg_purchase_value,
            pharmacies_visited,
            categories_purchased
        FROM customer_summary
        ORDER BY total_spent DESC
        LIMIT 20
    )";
}

string ComplexQueries::inventoryTurnover() {
    //анализ оборачиваемости запасов
    return R"(
        SELECT 
            m.name,
            c.category_name,
            p.pharmacy_name,
            m.quantity AS current_stock,
            COALESCE(SUM(s.quantity), 0) AS units_sold_last_month,
            CASE 
                WHEN COALESCE(AVG(s.quantity), 0) = 0 THEN 'Нет продаж'
                WHEN m.quantity <= COALESCE(AVG(s.quantity), 0) * 7 THEN 'Низкий запас'
                WHEN m.quantity <= COALESCE(AVG(s.quantity), 0) * 14 THEN 'Средний запас'
                ELSE 'Высокий запас'
            END AS stock_status
        FROM medicines m
        LEFT JOIN categories c ON m.category_id = c.category_id
        LEFT JOIN pharmacies p ON m.pharmacy_id = p.pharmacy_id
        LEFT JOIN sales s ON m.medicine_id = s.medicine_id 
            AND s.sale_date >= CURRENT_DATE - INTERVAL '30 days'
        GROUP BY m.medicine_id, m.name, c.category_name, p.pharmacy_name, m.quantity
        HAVING m.quantity > 0
        ORDER BY current_stock ASC
    )";
}

string ComplexQueries::findMedicineBySymptoms() {
    //поиск лекарств по категориям для аптекаря
    return R"(
        SELECT 
            c.category_name AS "Категория",
            m.name AS "Название лекарства",
            m.dosage AS "Дозировка",
            m.manufacturer AS "Производитель",
            m.price AS "Цена",
            m.quantity AS "Наличие",
            p.pharmacy_name AS "Аптека",
            CASE 
                WHEN m.expiration_date < CURRENT_DATE + 30 THEN 'Скоро истекает'
                ELSE 'Годен'
            END AS "Срок годности",
            CASE 
                WHEN m.prescription_required THEN 'По рецепту'
                ELSE 'Без рецепта'
            END AS "Требует рецепта"
        FROM medicines m
        JOIN categories c ON m.category_id = c.category_id
        JOIN pharmacies p ON m.pharmacy_id = p.pharmacy_id
        WHERE m.quantity > 0
        ORDER BY 
            c.category_name,
            m.prescription_required,
            m.price
    )";
}

string ComplexQueries::dailySalesSummary() {
    //дневная сводка продаж для закрытия смены
    return R"(
        WITH today_sales AS (
            SELECT 
                s.sale_id,
                s.sale_date,
                m.name AS medicine_name,
                c.category_name,
                p.pharmacy_name,
                e.full_name AS employee_name,
                s.quantity,
                s.total_price,
                s.customer_info
            FROM sales s
            JOIN medicines m ON s.medicine_id = m.medicine_id
            JOIN categories c ON m.category_id = c.category_id
            JOIN pharmacies p ON s.pharmacy_id = p.pharmacy_id
            JOIN employees e ON s.employee_id = e.employee_id
            WHERE DATE(s.sale_date) = CURRENT_DATE
        ),
        summary AS (
            SELECT 
                pharmacy_name AS "Аптека",
                COUNT(DISTINCT sale_id) AS "Количество продаж",
                SUM(quantity) AS "Продано единиц",
                ROUND(SUM(total_price), 2) AS "Общая выручка",
                ROUND(AVG(total_price), 2) AS "Средний чек",
                COUNT(DISTINCT customer_info) AS "Количество клиентов"
            FROM today_sales
            GROUP BY pharmacy_name
        ),
        top_medicines AS (
            SELECT 
                medicine_name AS "Лекарство",
                category_name AS "Категория",
                SUM(quantity) AS "Продано штук",
                ROUND(SUM(total_price), 2) AS "Выручка"
            FROM today_sales
            GROUP BY medicine_name, category_name
            ORDER BY SUM(quantity) DESC
            LIMIT 10
        ),
        employee_performance AS (
            SELECT 
                employee_name AS "Сотрудник",
                pharmacy_name AS "Аптека",
                COUNT(sale_id) AS "Продаж",
                ROUND(SUM(total_price), 2) AS "Выручка",
                ROUND(AVG(total_price), 2) AS "Средний чек"
            FROM today_sales
            GROUP BY employee_name, pharmacy_name
            ORDER BY SUM(total_price) DESC
        )
        
        SELECT 
            'ИТОГ ЗА ДЕНЬ' AS "Отчет",
            (SELECT SUM("Количество продаж") FROM summary) AS "Всего продаж",
            (SELECT SUM("Продано единиц") FROM summary) AS "Всего единиц",
            (SELECT SUM("Общая выручка") FROM summary) AS "Общая выручка",
            (SELECT ROUND(AVG("Средний чек"), 2) FROM summary) AS "Средний чек по сети"
        UNION ALL
        
        SELECT 
            'ПО АПТЕКАМ',
            CAST("Количество продаж" AS VARCHAR),
            CAST("Продано единиц" AS VARCHAR),
            CAST("Общая выручка" AS VARCHAR),
            CAST("Средний чек" AS VARCHAR)
        FROM summary
        
        UNION ALL
        
        SELECT 
            'ТОП ЛЕКАРСТВ',
            "Лекарство",
            "Категория",
            CAST("Продано штук" AS VARCHAR),
            CAST("Выручка" AS VARCHAR)
        FROM top_medicines
        
        UNION ALL
        
        SELECT 
            'СОТРУДНИКИ',
            "Сотрудник",
            "Аптека",
            CAST("Продаж" AS VARCHAR),
            CAST("Выручка" AS VARCHAR)
        FROM employee_performance
    )";
}
