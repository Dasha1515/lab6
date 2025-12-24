#include "PharmacyDB.h"
#include "ComplexQueries.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <cstring>
#include <string>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <locale>
#include <codecvt>
#include <map>

using namespace std;

//функция для определения ширины строки с учетом Unicode символов
int stringDisplayWidth(const string& str) {
    int width = 0;
    for (unsigned char c : str) {
        if ((c & 0xC0) != 0x80) {
            width++;
        }
    }
    return width;
}

//функция для обрезки строки до указанной ширины с добавлением многоточия
string truncateString(const string& str, int maxWidth) {
    if (stringDisplayWidth(str) <= maxWidth) {
        return str;
    }
    
    string result;
    int currentWidth = 0;
    
    for (size_t i = 0; i < str.length(); i++) {
        unsigned char c = str[i];
        if ((c & 0xC0) != 0x80) {
            if (currentWidth + 1 > maxWidth - 3) {
                result += "...";
                break;
            }
            currentWidth++;
        }
        result += c;
    }
    
    return result;
}

//функция для получения русских названий столбцов
string getRussianColumnName(const string& engName) {
    static const map<string, string> columnTranslations = {
        {"medicine_id", "ID лекарства"},
        {"name", "Название"},
        {"category_name", "Категория"},
        {"price", "Цена"},
        {"quantity", "Количество"},
        {"manufacturer", "Производитель"},
        {"expiration_date", "Срок годности"},
        {"pharmacy_name", "Аптека"},
        {"dosage", "Дозировка"},
        {"prescription_required", "Рецепт"},
        {"barcode", "Штрих-код"},
        {"category_id", "ID категории"},
        {"description", "Описание"},
        {"pharmacy_id", "ID аптеки"},
        {"address", "Адрес"},
        {"phone", "Телефон"},
        {"opening_hours", "Часы работы"},
        {"manager", "Менеджер"},
        {"employee_id", "ID сотрудника"},
        {"full_name", "ФИО"},
        {"position", "Должность"},
        {"hire_date", "Дата приема"},
        {"salary", "Зарплата"},
        {"email", "Email"},
        {"supplier_id", "ID поставщика"},
        {"company_name", "Компания"},
        {"contact_person", "Контактное лицо"},
        {"sale_id", "ID продажи"},
        {"sale_date", "Дата продажи"},
        {"total_price", "Общая стоимость"},
        {"customer_info", "Информация о покупателе"},
        {"employee", "Сотрудник"},
        {"total_sales", "Всего продаж"},
        {"total_units_sold", "Продано единиц"},
        {"total_revenue", "Общая выручка"},
        {"avg_sale_value", "Средний чек"},
        {"max_sale_value", "Макс. чек"},
        {"unique_customers", "Уникальные клиенты"},
        {"total_value", "Общая стоимость"},
        {"sales_count", "Количество продаж"},
        {"total_quantity", "Общее количество"},
        {"employees_count", "Количество сотрудников"},
        {"revenue_generated", "Сгенерировано выручки"},
        {"inventory_value", "Стоимость запасов"},
        {"avg_price", "Средняя цена"},
        {"units_sold", "Продано единиц"},
        {"total_stock", "Общий запас"},
        {"total_medicines", "Всего лекарств"},
        {"month", "Месяц"},
        {"employee_count", "Кол-во сотрудников"},
        {"medicine_variety", "Ассортимент"},
        {"total_inventory", "Общие запасы"},
        {"revenue_per_sale", "Выручка на продажу"},
        {"revenue_per_employee", "Выручка на сотрудника"},
        {"total_deliveries", "Всего поставок"},
        {"total_units_supplied", "Поставлено единиц"},
        {"total_spent", "Всего потрачено"},
        {"avg_unit_price", "Средняя цена за единицу"},
        {"medicines_supplied", "Поставлено лекарств"},
        {"pharmacies_served", "Обслуживаемых аптек"},
        {"first_delivery", "Первая поставка"},
        {"last_delivery", "Последняя поставка"},
        {"total_units_sold", "Продано всего"},
        {"avg_purchase_value", "Средняя покупка"},
        {"days_until_expiry", "Дней до истечения"},
        {"risk_level", "Уровень риска"},
        {"potential_loss", "Потенциальные потери"},
        {"current_stock", "Текущий запас"},
        {"units_sold_last_month", "Продано за месяц"},
        {"stock_status", "Статус запаса"},
        {"total_purchases", "Всего покупок"},
        {"total_items_bought", "Всего куплено товаров"},
        {"total_spent", "Всего потрачено"},
        {"avg_purchase_value", "Средний чек"},
        {"pharmacies_visited", "Посещенных аптек"},
        {"categories_purchased", "Покупаемых категорий"},
        {"units_sold_last_month", "Продано за месяц"},
        {"total_units_supplied", "Всего поставлено"},
        {"medicines_supplied", "Поставлено лекарств"},
        {"pharmacies_served", "Обслуживаемых аптек"},
        {"first_delivery", "Первая поставка"},
        {"last_delivery", "Последняя поставка"}
    };
    
    auto it = columnTranslations.find(engName);
    if (it != columnTranslations.end()) {
        return it->second;
    }
    
    return engName;
}

//конструктор класса PharmacyDB
PharmacyDB::PharmacyDB(const string& connStr) {
    conn = PQconnectdb(connStr.c_str());
}

//деструктор класса PharmacyDB
PharmacyDB::~PharmacyDB() {
    if (conn) PQfinish(conn);
}

//проверка подключения к базе данных
bool PharmacyDB::isConnected() const {
    return conn && PQstatus(conn) == CONNECTION_OK;
}

//выполнение запроса с выводом результатов
void PharmacyDB::executeQuery(const string& query) {
    if (!isConnected()) {
        return;
    }
    
    PGresult* res = PQexec(conn, query.c_str());
    
    ExecStatusType status = PQresultStatus(res);
    
    if (status == PGRES_TUPLES_OK) {
        printFormattedResult(res);
    }
    
    PQclear(res);
}

//выполнение запроса без вывода результатов (для служебных операций)
void PharmacyDB::executeQueryNoPrint(const string& query) {
    if (!isConnected()) return;
    
    //подавление NOTICE сообщений для DROP/CREATE команд
    if (query.find("DROP") != string::npos || query.find("CREATE") != string::npos) {
        PGresult* noticeRes = PQexec(conn, "SET client_min_messages TO WARNING;");
        PQclear(noticeRes);
    }
    
    PGresult* res = PQexec(conn, query.c_str());
    
    //восстановление настроек
    if (query.find("DROP") != string::npos || query.find("CREATE") != string::npos) {
        PGresult* noticeRes = PQexec(conn, "SET client_min_messages TO NOTICE;");
        PQclear(noticeRes);
    }
    
    PQclear(res);
}

//вывод результата запроса
void PharmacyDB::printResult(PGresult* res) {
    printFormattedResult(res);
}

//форматированный вывод результата запроса
void PharmacyDB::printFormattedResult(PGresult* res) {
    int rows = PQntuples(res);
    int cols = PQnfields(res);
    
    if (rows == 0) {
        cout << "\n+----------------------------------+" << endl;
        cout << "|      Запрос вернул 0 строк      |" << endl;
        cout << "+----------------------------------+" << endl;
        return;
    }
    
    vector<int> colWidths(cols, 0);
    vector<string> russianHeaders(cols);
    
    //определение ширины столбцов
    for (int j = 0; j < cols; j++) {
        string engHeader = PQfname(res, j);
        russianHeaders[j] = getRussianColumnName(engHeader);
        colWidths[j] = stringDisplayWidth(russianHeaders[j]);
        
        for (int i = 0; i < rows; i++) {
            const char* val = PQgetvalue(res, i, j);
            if (val) {
                string valueStr(val);
                int width = stringDisplayWidth(valueStr);
                if (width > colWidths[j]) {
                    colWidths[j] = width;
                }
            }
        }
        
        colWidths[j] += 2;
        if (colWidths[j] > 40) colWidths[j] = 40;
    }
    
    //вывод верхней границы таблицы
    cout << "\n+";
    for (int j = 0; j < cols; j++) {
        cout << string(colWidths[j], '-') << "+";
    }
    cout << endl;
    
    //вывод заголовков столбцов
    cout << "|";
    for (int j = 0; j < cols; j++) {
        string header = russianHeaders[j];
        int headerWidth = stringDisplayWidth(header);
        int padding = colWidths[j] - headerWidth - 1;
        
        cout << " " << header << string(padding, ' ') << "|";
    }
    cout << endl;
    
    //вывод разделителя заголовков
    cout << "+";
    for (int j = 0; j < cols; j++) {
        cout << string(colWidths[j], '-') << "+";
    }
    cout << endl;
    
    //вывод данных таблицы
    for (int i = 0; i < rows; i++) {
        cout << "|";
        for (int j = 0; j < cols; j++) {
            const char* val = PQgetvalue(res, i, j);
            string cellValue = val ? val : "NULL";
            
            cellValue = truncateString(cellValue, colWidths[j] - 2);
            
            int cellWidth = stringDisplayWidth(cellValue);
            int padding = colWidths[j] - cellWidth - 1;
            
            cout << " " << cellValue << string(padding, ' ') << "|";
        }
        cout << endl;
        
        //вывод промежуточного разделителя каждые 10 строк
        if ((i + 1) % 10 == 0 && (i + 1) < rows) {
            cout << "+";
            for (int j = 0; j < cols; j++) {
                cout << string(colWidths[j], '-') << "+";
            }
            cout << endl;
        }
    }
    
    //вывод нижней границы таблицы
    cout << "+";
    for (int j = 0; j < cols; j++) {
        cout << string(colWidths[j], '-') << "+";
    }
    cout << endl;
    
    //вывод статистики
    cout << "Всего строк: " << rows << " | Столбцов: " << cols << endl;
}

//создание таблиц базы данных
void PharmacyDB::createTables() {
    //отключение NOTICE сообщений при создании таблиц
    executeQueryNoPrint("SET client_min_messages TO WARNING;");
    
    //создание таблицы сотрудников
    executeQueryNoPrint("DROP TABLE IF EXISTS employees CASCADE");
    executeQueryNoPrint("CREATE TABLE employees ("
                       "employee_id SERIAL PRIMARY KEY,"
                       "full_name VARCHAR(100) NOT NULL,"
                       "position VARCHAR(50) NOT NULL,"
                       "hire_date DATE NOT NULL DEFAULT CURRENT_DATE,"
                       "salary DECIMAL(10, 2),"
                       "phone VARCHAR(20),"
                       "email VARCHAR(100),"
                       "pharmacy_id INTEGER"
                       ")");
    
    //создание таблицы аптек
    executeQueryNoPrint("DROP TABLE IF EXISTS pharmacies CASCADE");
    executeQueryNoPrint("CREATE TABLE pharmacies ("
                       "pharmacy_id SERIAL PRIMARY KEY,"
                       "pharmacy_name VARCHAR(100) NOT NULL,"
                       "address VARCHAR(200) NOT NULL,"
                       "phone VARCHAR(20),"
                       "opening_hours VARCHAR(50),"
                       "manager_id INTEGER"
                       ")");
    
    //добавление внешнего ключа для pharmacy_id в employees
    executeQueryNoPrint("ALTER TABLE employees ADD CONSTRAINT fk_pharmacy "
                       "FOREIGN KEY (pharmacy_id) REFERENCES pharmacies(pharmacy_id) ON DELETE CASCADE");
    
    //создание таблицы поставщиков
    executeQueryNoPrint("DROP TABLE IF EXISTS suppliers CASCADE");
    executeQueryNoPrint("CREATE TABLE suppliers ("
                       "supplier_id SERIAL PRIMARY KEY,"
                       "company_name VARCHAR(100) NOT NULL,"
                       "contact_person VARCHAR(100),"
                       "phone VARCHAR(20),"
                       "email VARCHAR(100),"
                       "address VARCHAR(200)"
                       ")");
    
    //создание таблицы категорий лекарств
    executeQueryNoPrint("DROP TABLE IF EXISTS categories CASCADE");
    executeQueryNoPrint("CREATE TABLE categories ("
                       "category_id SERIAL PRIMARY KEY,"
                       "category_name VARCHAR(50) UNIQUE NOT NULL,"
                       "description TEXT"
                       ")");
    
    //создание таблицы лекарств
    executeQueryNoPrint("DROP TABLE IF EXISTS medicines CASCADE");
    executeQueryNoPrint("CREATE TABLE medicines ("
                       "medicine_id SERIAL PRIMARY KEY,"
                       "name VARCHAR(150) NOT NULL,"
                       "category_id INTEGER REFERENCES categories(category_id) ON DELETE SET NULL,"
                       "pharmacy_id INTEGER REFERENCES pharmacies(pharmacy_id) ON DELETE CASCADE,"
                       "supplier_id INTEGER REFERENCES suppliers(supplier_id) ON DELETE SET NULL,"
                       "price DECIMAL(10, 2) NOT NULL CHECK (price > 0),"
                       "quantity INTEGER NOT NULL DEFAULT 0 CHECK (quantity >= 0),"
                       "dosage VARCHAR(50),"
                       "manufacturer VARCHAR(100),"
                       "expiration_date DATE,"
                       "prescription_required BOOLEAN DEFAULT FALSE,"
                       "barcode VARCHAR(50) UNIQUE"
                       ")");
    
    //создание таблицы продаж
    executeQueryNoPrint("DROP TABLE IF EXISTS sales CASCADE");
    executeQueryNoPrint("CREATE TABLE sales ("
                       "sale_id SERIAL PRIMARY KEY,"
                       "medicine_id INTEGER REFERENCES medicines(medicine_id) ON DELETE RESTRICT,"
                       "pharmacy_id INTEGER REFERENCES pharmacies(pharmacy_id) ON DELETE RESTRICT,"
                       "employee_id INTEGER REFERENCES employees(employee_id) ON DELETE RESTRICT,"
                       "sale_date TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,"
                       "quantity INTEGER NOT NULL CHECK (quantity > 0),"
                       "total_price DECIMAL(10, 2) NOT NULL CHECK (total_price > 0),"
                       "customer_info TEXT"
                       ")");
    
    //создание таблицы поставок
    executeQueryNoPrint("DROP TABLE IF EXISTS deliveries CASCADE");
    executeQueryNoPrint("CREATE TABLE deliveries ("
                       "delivery_id SERIAL PRIMARY KEY,"
                       "medicine_id INTEGER REFERENCES medicines(medicine_id) ON DELETE RESTRICT,"
                       "pharmacy_id INTEGER REFERENCES pharmacies(pharmacy_id) ON DELETE RESTRICT,"
                       "supplier_id INTEGER REFERENCES suppliers(supplier_id) ON DELETE RESTRICT,"
                       "delivery_date DATE NOT NULL DEFAULT CURRENT_DATE,"
                       "quantity INTEGER NOT NULL CHECK (quantity > 0),"
                       "unit_price DECIMAL(10, 2) NOT NULL CHECK (unit_price > 0),"
                       "total_cost DECIMAL(10, 2) NOT NULL CHECK (total_cost > 0),"
                       "invoice_number VARCHAR(50)"
                       ")");
    
    //обновление внешнего ключа для менеджера аптеки
    executeQueryNoPrint("ALTER TABLE pharmacies ADD CONSTRAINT fk_manager "
                       "FOREIGN KEY (manager_id) REFERENCES employees(employee_id) ON DELETE SET NULL");
    
    //включение обратно NOTICE сообщений
    executeQueryNoPrint("SET client_min_messages TO NOTICE;");
}

//вставка тестовых данных
void PharmacyDB::insertSampleData() {
    //вставка категорий
    executeQueryNoPrint("INSERT INTO categories (category_name, description) VALUES "
                       "('Анальгетики', 'Обезболивающие препараты'),"
                       "('Антибиотики', 'Противобактериальные средства'),"
                       "('Антигистаминные', 'Против аллергии'),"
                       "('Сердечно-сосудистые', 'Препараты для сердца и сосудов'),"
                       "('Желудочно-кишечные', 'Препараты для ЖКТ'),"
                       "('Витамины', 'Витамины и БАДы'),"
                       "('Наружные средства', 'Мази, гели, кремы'),"
                       "('Противовирусные', 'Противовирусные препараты')");
    
    //вставка поставщиков
    executeQueryNoPrint("INSERT INTO suppliers (company_name, contact_person, phone, email, address) VALUES "
                       "('Фармакорп', 'Иванов Петр', '+7(495)111-22-33', 'order@pharmacorp.ru', 'Москва, ул. Фармацевтов, 1'),"
                       "('Медика Групп', 'Сидорова Анна', '+7(812)222-33-44', 'supply@medicagroup.ru', 'Санкт-Петербург, пр. Медицинский, 10'),"
                       "('Здоровье Плюс', 'Козлов Дмитрий', '+7(843)333-44-55', 'info@healthplus.ru', 'Казань, ул. Здоровья, 15'),"
                       "('Биофарм', 'Николаева Ольга', '+7(383)444-55-66', 'sales@biofarm.ru', 'Новосибирск, ул. Биологическая, 20'),"
                       "('Аптекарь', 'Васильев Сергей', '+7(343)555-66-77', 'contact@aptekar.ru', 'Екатеринбург, ул. Аптекарская, 5')");
    
    //вставка аптек
    executeQueryNoPrint("INSERT INTO pharmacies (pharmacy_name, address, phone, opening_hours) VALUES "
                       "('Аптека №1 Центральная', 'Москва, ул. Центральная, 10', '+7(495)123-45-67', '08:00-22:00'),"
                       "('Аптека №2 Северная', 'Москва, пр. Северный, 25', '+7(495)234-56-78', '09:00-21:00'),"
                       "('Аптека №3 Южная', 'Москва, ул. Южная, 15', '+7(495)345-67-89', '08:30-20:30'),"
                       "('Аптека Здоровье', 'Санкт-Петербург, Невский пр., 50', '+7(812)456-78-90', '24 часа'),"
                       "('Аптека Фарма', 'Казань, ул. Баумана, 30', '+7(843)567-89-01', '09:00-20:00')");
    
    //вставка сотрудников
    executeQueryNoPrint("INSERT INTO employees (full_name, position, pharmacy_id, hire_date, salary, phone, email) VALUES "
                       "('Смирнова Елена Владимировна', 'Провизор', 1, '2020-03-15', 55000.00, '+7(916)111-22-33', 'smirnova@pharmacy1.ru'),"
                       "('Иванов Алексей Петрович', 'Фармацевт', 1, '2021-06-10', 45000.00, '+7(916)222-33-44', 'ivanov@pharmacy1.ru'),"
                       "('Петрова Мария Сергеевна', 'Заведующая', 2, '2019-08-20', 65000.00, '+7(916)333-44-55', 'petrova@pharmacy2.ru'),"
                       "('Сидоров Дмитрий Николаевич', 'Фармацевт', 2, '2022-01-12', 43000.00, '+7(916)444-55-66', 'sidorov@pharmacy2.ru'),"
                       "('Кузнецова Анна Игоревна', 'Провизор', 3, '2020-11-05', 53000.00, '+7(916)555-66-77', 'kuznetsova@pharmacy3.ru'),"
                       "('Васильев Павел Андреевич', 'Фармацевт', 4, '2023-02-28', 42000.00, '+7(916)666-77-88', 'vasilev@pharmacy4.ru'),"
                       "('Николаева Ольга Викторовна', 'Заведующая', 5, '2018-04-10', 62000.00, '+7(916)777-88-99', 'nikolaeva@pharmacy5.ru'),"
                       "('Алексеев Игорь Сергеевич', 'Фармацевт', 5, '2021-09-15', 44000.00, '+7(916)888-99-00', 'alekseev@pharmacy5.ru')");
    
    //обновление менеджеров аптек
    executeQueryNoPrint("UPDATE pharmacies SET manager_id = 1 WHERE pharmacy_id = 1");
    executeQueryNoPrint("UPDATE pharmacies SET manager_id = 3 WHERE pharmacy_id = 2");
    executeQueryNoPrint("UPDATE pharmacies SET manager_id = 5 WHERE pharmacy_id = 3");
    executeQueryNoPrint("UPDATE pharmacies SET manager_id = 6 WHERE pharmacy_id = 4");
    executeQueryNoPrint("UPDATE pharmacies SET manager_id = 7 WHERE pharmacy_id = 5");
    
    //вставка лекарств
    executeQueryNoPrint("INSERT INTO medicines (name, category_id, pharmacy_id, supplier_id, price, quantity, dosage, manufacturer, expiration_date, prescription_required, barcode) VALUES "
                       "('Парацетамол', 1, 1, 1, 50.00, 150, '500 мг', 'Фармстандарт', '2025-12-31', false, '4601234567890'),"
                       "('Нурофен', 1, 2, 2, 180.00, 80, '200 мг', 'Рекитт Бенкизер', '2024-10-15', false, '4602345678901'),"
                       "('Амоксициллин', 2, 3, 1, 120.00, 60, '500 мг', 'Синтез', '2024-08-30', true, '4603456789012'),"
                       "('Азитромицин', 2, 1, 3, 350.00, 40, '250 мг', 'Верофарм', '2025-05-20', true, '4604567890123'),"
                       "('Зиртек', 3, 2, 4, 280.00, 70, '10 мг', 'ЮСБ Фарма', '2025-03-10', false, '4605678901234'),"
                       "('Лоратадин', 3, 3, 5, 90.00, 120, '10 мг', 'Оболенское', '2024-12-31', false, '4606789012345'),"
                       "('Эналаприл', 4, 4, 2, 75.00, 90, '5 мг', 'Гедеон Рихтер', '2025-06-15', true, '4607890123456'),"
                       "('Амлодипин', 4, 5, 1, 110.00, 65, '10 мг', 'Тева', '2025-04-30', true, '4608901234567'),"
                       "('Мезим', 5, 1, 3, 320.00, 45, '10000 ЕД', 'Берлин-Хеми', '2024-11-20', false, '4609012345678'),"
                       "('Эспумизан', 5, 2, 4, 420.00, 30, '40 мг', 'Берлин-Хеми', '2025-02-28', false, '4610123456789'),"
                       "('Компливит', 6, 3, 5, 250.00, 100, '-', 'Фармстандарт', '2024-09-15', false, '4611234567890'),"
                       "('Витрум', 6, 4, 1, 580.00, 50, '-', 'Юнифарм', '2025-01-31', false, '4612345678901'),"
                       "('Фастум гель', 7, 5, 2, 380.00, 85, '2.5%', 'А.Менрарини', '2024-07-30', false, '4613456789012'),"
                       "('Бепантен', 7, 1, 3, 290.00, 110, '5%', 'Байер', '2025-08-15', false, '4614567890123'),"
                       "('Арбидол', 8, 2, 4, 520.00, 55, '100 мг', 'Фармстандарт', '2024-12-31', false, '4615678901234'),"
                       "('Кагоцел', 8, 3, 5, 310.00, 75, '12 мг', 'Ниармедик', '2025-03-25', false, '4616789012345'),"
                       "('Аспирин', 1, 4, 1, 65.00, 200, '100 мг', 'Байер', '2025-09-30', false, '4617890123456'),"
                       "('Валидол', 4, 5, 2, 40.00, 180, '60 мг', 'Фармстандарт', '2024-10-31', false, '4618901234567'),"
                       "('Активированный уголь', 5, 1, 3, 25.00, 300, '250 мг', 'Обновление', '2026-01-01', false, '4619012345678'),"
                       "('Йод', 7, 2, 4, 35.00, 150, '5%', 'Тульская фармация', '2025-12-31', false, '4620123456789')");
    
    //вставка продаж
    executeQueryNoPrint("INSERT INTO sales (medicine_id, pharmacy_id, employee_id, sale_date, quantity, total_price, customer_info) VALUES "
                       "(1, 1, 1, '2024-01-15 10:30:00', 2, 100.00, 'Иванова М.П.'),"
                       "(3, 2, 3, '2024-01-16 14:20:00', 1, 120.00, 'Сидоров А.В.'),"
                       "(5, 3, 5, '2024-01-17 11:15:00', 1, 280.00, 'Петрова Е.С.'),"
                       "(7, 1, 2, '2024-01-18 16:40:00', 3, 225.00, 'Рецепт №12345'),"
                       "(10, 4, 6, '2024-01-19 09:50:00', 1, 420.00, 'Кузнецов Д.И.'),"
                       "(12, 5, 7, '2024-01-20 13:25:00', 2, 1160.00, 'Смирнова Л.К.'),"
                       "(15, 2, 4, '2024-01-21 15:30:00', 1, 520.00, 'Алексеев П.Н.'),"
                       "(18, 3, 5, '2024-01-22 12:10:00', 5, 200.00, 'Васильева Т.М.'),"
                       "(2, 1, 1, '2024-01-23 17:00:00', 2, 360.00, 'Николаев С.В.'),"
                       "(4, 5, 8, '2024-01-24 10:45:00', 1, 350.00, 'Рецепт №12346'),"
                       "(1, 1, 1, CURRENT_DATE - INTERVAL '1 day', 3, 150.00, 'Петров И.С.'),"
                       "(2, 2, 3, CURRENT_DATE, 1, 180.00, 'Сидорова А.П.'),"
                       "(3, 3, 5, CURRENT_DATE, 2, 240.00, 'Козлов Д.В.'),"
                       "(5, 4, 6, CURRENT_DATE, 1, 280.00, 'Никитин М.О.'),"
                       "(8, 5, 8, CURRENT_DATE, 1, 110.00, 'Федорова Л.Н.')");
    
    //вставка поставок
    executeQueryNoPrint("INSERT INTO deliveries (medicine_id, pharmacy_id, supplier_id, delivery_date, quantity, unit_price, total_cost, invoice_number) VALUES "
                       "(1, 1, 1, '2024-01-10', 100, 40.00, 4000.00, 'INV-2024-001'),"
                       "(2, 2, 2, '2024-01-11', 50, 150.00, 7500.00, 'INV-2024-002'),"
                       "(3, 3, 1, '2024-01-12', 30, 100.00, 3000.00, 'INV-2024-003'),"
                       "(5, 1, 4, '2024-01-13', 40, 250.00, 10000.00, 'INV-2024-004'),"
                       "(7, 4, 2, '2024-01-14', 25, 65.00, 1625.00, 'INV-2024-005'),"
                       "(10, 5, 3, '2024-01-15', 20, 350.00, 7000.00, 'INV-2024-006'),"
                       "(12, 2, 1, '2024-01-16', 30, 500.00, 15000.00, 'INV-2024-007'),"
                       "(15, 3, 4, '2024-01-17', 35, 450.00, 15750.00, 'INV-2024-008'),"
                       "(18, 1, 2, '2024-01-18', 100, 35.00, 3500.00, 'INV-2024-009'),"
                       "(20, 5, 4, '2024-01-19', 80, 30.00, 2400.00, 'INV-2024-010')");
}

//инициализация базы данных (создание таблиц и вставка данных)
void PharmacyDB::initializeDatabase() {
    createTables();
    insertSampleData();
}

//выполнение сложного аналитического запроса
void PharmacyDB::executeComplexQuery(int queryType) {
    string query;
    
    switch(queryType) {
        case 1: query = ComplexQueries::monthlySalesReport(); break;
        case 2: query = ComplexQueries::pharmacyPerformanceComparison(); break;
        case 3: query = ComplexQueries::supplierEfficiencyReport(); break;
        case 4: query = ComplexQueries::employeeSalesAnalysis(); break;
        case 5: query = ComplexQueries::categoryProfitability(); break;
        case 6: query = ComplexQueries::expirationRiskReport(); break;
        case 7: query = ComplexQueries::customerBehaviorAnalysis(); break;
        case 8: query = ComplexQueries::inventoryTurnover(); break;
        case 9: query = ComplexQueries::findMedicineBySymptoms(); break;
        case 10: query = ComplexQueries::dailySalesSummary(); break;
        default: return;
    }
    
    executeQuery(query);
}

//отображение меню обычных запросов
void PharmacyDB::showSimpleQueriesMenu() {
    cout << "\n" << string(60, '=') << endl;
    cout << "           ОБЫЧНЫЕ ЗАПРОСЫ" << endl;
    cout << string(60, '=') << endl;
    cout << " 1. Просмотреть все лекарства" << endl;
    cout << " 2. Найти лекарство по названию" << endl;
    cout << " 3. Показать лекарства по категории" << endl;
    cout << " 4. Показать просроченные лекарства" << endl;
    cout << " 5. Показать все аптеки" << endl;
    cout << " 6. Показать сотрудников аптеки" << endl;
    cout << " 7. Показать продажи за период" << endl;
    cout << " 8. Показать остатки на складе" << endl;
    cout << " 9. Добавить новое лекарство" << endl;
    cout << "10. Зарегистрировать продажу" << endl;
    cout << "11. Показать топ-продаваемых лекарств" << endl;
    cout << "12. Статистика по аптекам" << endl;
    cout << " 0. Назад в главное меню" << endl;
    cout << string(60, '=') << endl;
    cout << "Выберите действие (0-12): ";
}

//отображение меню сложных аналитических запросов
void PharmacyDB::showComplexQueriesMenu() {
    cout << "\n" << string(60, '=') << endl;
    cout << "           СЛОЖНЫЕ АНАЛИТИЧЕСКИЕ ЗАПРОСЫ" << endl;
    cout << string(60, '=') << endl;
    cout << " 1. Ежемесячный отчет по продажам" << endl;
    cout << " 2. Сравнение эффективности аптек" << endl;
    cout << " 3. Отчет по поставщикам" << endl;
    cout << " 4. Анализ продаж сотрудников" << endl;
    cout << " 5. Рентабельность категорий" << endl;
    cout << " 6. Отчет по сроку годности" << endl;
    cout << " 7. Анализ покупателей" << endl;
    cout << " 8. Оборачиваемость запасов" << endl;
    cout << " 9. Поиск лекарств по категориям" << endl;
    cout << "10. Сводка продаж за сегодня" << endl;
    cout << " 0. Назад в главное меню" << endl;
    cout << string(60, '=') << endl;
    cout << "Выберите действие (0-10): ";
}

//отображение главного меню
void PharmacyDB::showMenu() {
    cout << "\n" << string(60, '=') << endl;
    cout << "       СИСТЕМА УПРАВЛЕНИЯ СЕТЬЮ АПТЕК" << endl;
    cout << string(60, '=') << endl;
    cout << "1. Обычные запросы" << endl;
    cout << "2. Сложные аналитические запросы" << endl;
    cout << "3. Ввод произвольного SQL-запроса" << endl;
    cout << "0. Выход" << endl;
    cout << string(60, '=') << endl;
    cout << "Выберите действие (0-3): ";
}

//главный цикл работы приложения
void PharmacyDB::run() {
    int choice;
    string input;
    
    while (true) {
        showMenu();
        getline(cin, input);
        
        try {
            choice = stoi(input);
        } catch (...) {
            continue;
        }
        
        string name, categoryId, pharmacyId, supplierId, price, qty;
        string manufacturer, medId, employeeId, customerInfo;
        string startDate, endDate, barcode, totalPrice;
        
        switch (choice) {
            case 0:
                return;
                
            case 1: {
                int simpleChoice;
                while (true) {
                    showSimpleQueriesMenu();
                    getline(cin, input);
                    
                    try {
                        simpleChoice = stoi(input);
                    } catch (...) {
                        continue;
                    }
                    
                    if (simpleChoice == 0) break;
                    
                    switch (simpleChoice) {
                        case 1:
                            executeQuery("SELECT m.medicine_id, m.name, c.category_name, m.price, m.quantity, "
                                        "m.manufacturer, m.expiration_date FROM medicines m "
                                        "LEFT JOIN categories c ON m.category_id = c.category_id "
                                        "ORDER BY m.name");
                            break;
                            
                        case 2:
                            cout << "\nВведите название лекарства (или часть названия): ";
                            getline(cin, input);
                            executeQuery("SELECT m.name, c.category_name, m.price, m.quantity, "
                                        "m.manufacturer, m.expiration_date, p.pharmacy_name "
                                        "FROM medicines m "
                                        "LEFT JOIN categories c ON m.category_id = c.category_id "
                                        "LEFT JOIN pharmacies p ON m.pharmacy_id = p.pharmacy_id "
                                        "WHERE m.name ILIKE '%" + input + "%'");
                            break;
                            
                        case 3:
                            executeQuery("SELECT category_id, category_name, description FROM categories ORDER BY category_name");
                            cout << "\nВведите ID категории: ";
                            getline(cin, input);
                            executeQuery("SELECT m.name, m.price, m.quantity, m.manufacturer, "
                                        "m.expiration_date FROM medicines m "
                                        "WHERE m.category_id = " + input + " ORDER BY m.name");
                            break;
                            
                        case 4:
                            executeQuery("SELECT m.name, c.category_name, m.quantity, "
                                        "m.expiration_date, p.pharmacy_name "
                                        "FROM medicines m "
                                        "LEFT JOIN categories c ON m.category_id = c.category_id "
                                        "LEFT JOIN pharmacies p ON m.pharmacy_id = p.pharmacy_id "
                                        "WHERE m.expiration_date < CURRENT_DATE "
                                        "ORDER BY m.expiration_date");
                            break;
                            
                        case 5:
                            executeQuery("SELECT p.pharmacy_id, p.pharmacy_name, p.address, "
                                        "p.phone, p.opening_hours, e.full_name as manager "
                                        "FROM pharmacies p "
                                        "LEFT JOIN employees e ON p.manager_id = e.employee_id "
                                        "ORDER BY p.pharmacy_name");
                            break;
                            
                        case 6:
                            cout << "\nВведите ID аптеки: ";
                            getline(cin, input);
                            executeQuery("SELECT e.employee_id, e.full_name, e.position, "
                                        "e.hire_date, e.salary, e.phone, e.email "
                                        "FROM employees e "
                                        "WHERE e.pharmacy_id = " + input + " "
                                        "ORDER BY e.position, e.full_name");
                            break;
                            
                        case 7:
                            cout << "\nВведите начальную дату (ГГГГ-ММ-ДД): ";
                            getline(cin, startDate);
                            cout << "Введите конечную дату (ГГГГ-ММ-ДД): ";
                            getline(cin, endDate);
                            executeQuery("SELECT s.sale_date, m.name, p.pharmacy_name, "
                                        "e.full_name as employee, s.quantity, s.total_price, "
                                        "s.customer_info "
                                        "FROM sales s "
                                        "JOIN medicines m ON s.medicine_id = m.medicine_id "
                                        "JOIN pharmacies p ON s.pharmacy_id = p.pharmacy_id "
                                        "JOIN employees e ON s.employee_id = e.employee_id "
                                        "WHERE s.sale_date BETWEEN '" + startDate + "' AND '" + endDate + "' "
                                        "ORDER BY s.sale_date DESC");
                            break;
                            
                        case 8:
                            executeQuery("SELECT m.name, c.category_name, m.quantity, "
                                        "m.price, (m.price * m.quantity) as total_value, "
                                        "p.pharmacy_name "
                                        "FROM medicines m "
                                        "LEFT JOIN categories c ON m.category_id = c.category_id "
                                        "LEFT JOIN pharmacies p ON m.pharmacy_id = p.pharmacy_id "
                                        "WHERE m.quantity > 0 "
                                        "ORDER BY m.quantity DESC");
                            break;
                            
                        case 9:
                            cout << "\nВведите название: ";
                            getline(cin, name);
                            cout << "Введите ID категории: ";
                            getline(cin, categoryId);
                            cout << "Введите ID аптеки: ";
                            getline(cin, pharmacyId);
                            cout << "Введите ID поставщика: ";
                            getline(cin, supplierId);
                            cout << "Введите цену: ";
                            getline(cin, price);
                            cout << "Введите количество: ";
                            getline(cin, qty);
                            cout << "Введите производителя: ";
                            getline(cin, manufacturer);
                            
                            srand(time(nullptr));
                            barcode = "4" + to_string(1000000000 + rand() % 900000000);
                            
                            executeQuery("INSERT INTO medicines (name, category_id, pharmacy_id, "
                                        "supplier_id, price, quantity, manufacturer, barcode) "
                                        "VALUES ('" + name + "', " + categoryId + ", " + pharmacyId + ", "
                                        + supplierId + ", " + price + ", " + qty + ", '"
                                        + manufacturer + "', '" + barcode + "')");
                            break;
                            
                        case 10:
                            cout << "\nВведите ID лекарства: ";
                            getline(cin, medId);
                            cout << "Введите ID аптеки: ";
                            getline(cin, pharmacyId);
                            cout << "Введите ID сотрудника: ";
                            getline(cin, employeeId);
                            cout << "Введите количество: ";
                            getline(cin, qty);
                            cout << "Введите информацию о покупателе: ";
                            getline(cin, customerInfo);
                            cout << "Введите общую стоимость продажи: ";
                            getline(cin, totalPrice);
                            
                            executeQuery("INSERT INTO sales (medicine_id, pharmacy_id, employee_id, "
                                        "quantity, total_price, customer_info) "
                                        "VALUES (" + medId + ", " + pharmacyId + ", " + employeeId + ", "
                                        + qty + ", " + totalPrice + ", '" + customerInfo + "')");
                            
                            executeQuery("UPDATE medicines SET quantity = quantity - " + qty + 
                                        " WHERE medicine_id = " + medId + " AND quantity >= " + qty);
                            break;
                            
                        case 11:
                            executeQuery("SELECT m.name, c.category_name, COUNT(s.sale_id) as sales_count, "
                                        "SUM(s.quantity) as total_quantity, SUM(s.total_price) as total_revenue "
                                        "FROM sales s "
                                        "JOIN medicines m ON s.medicine_id = m.medicine_id "
                                        "LEFT JOIN categories c ON m.category_id = c.category_id "
                                        "GROUP BY m.name, c.category_name "
                                        "ORDER BY total_quantity DESC "
                                        "LIMIT 10");
                            break;
                            
                        case 12:
                            executeQuery("SELECT p.pharmacy_name, p.address, "
                                        "COUNT(DISTINCT e.employee_id) as employees_count, "
                                        "COUNT(s.sale_id) as sales_count, "
                                        "COALESCE(SUM(s.total_price), 0) as total_revenue "
                                        "FROM pharmacies p "
                                        "LEFT JOIN employees e ON p.pharmacy_id = e.pharmacy_id "
                                        "LEFT JOIN sales s ON p.pharmacy_id = s.pharmacy_id "
                                        "GROUP BY p.pharmacy_id, p.pharmacy_name, p.address "
                                        "ORDER BY total_revenue DESC");
                            break;
                    }
                    
                    cout << "\nНажмите Enter для продолжения...";
                    getline(cin, input);
                }
                break;
            }
                
            case 2: {
                int complexChoice;
                while (true) {
                    showComplexQueriesMenu();
                    getline(cin, input);
                    
                    try {
                        complexChoice = stoi(input);
                    } catch (...) {
                        continue;
                    }
                    
                    if (complexChoice == 0) break;
                    
                    executeComplexQuery(complexChoice);
                    
                    cout << "\nНажмите Enter для продолжения...";
                    getline(cin, input);
                }
                break;
            }
                
            case 3:
                cout << "\nВведите SQL-запрос (или 'back' для возврата):" << endl;
                cout << "SQL> ";
                getline(cin, input);
                if (input != "back" && input != "назад") {
                    executeQuery(input);
                    
                    cout << "\nНажмите Enter для продолжения...";
                    getline(cin, input);
                }
                break;
        }
    }
}
