#pragma once
// Registry.h — реєстр порушень: усі операції з даними інформаційної системи
#include <string>
#include <vector>
#include "Database.h"
#include "Models.h"

// Умови відбору порушень
struct ViolationFilter {
    std::string dateFrom;   // РРРР-ММ-ДД, порожній рядок — без обмеження
    std::string dateTo;
    int status = -1;        // -1 — усі, інакше значення ViolationStatus
    int driverId = 0;       // 0 — усі водії
    int inspectorId = 0;    // 0 — усі інспектори
};

// Рядок статистики (стаття або водій)
struct StatRow {
    std::string name;
    std::string details;
    int count = 0;
    int sum = 0;
};

// Підсумки за період
struct Statistics {
    int total = 0, totalSum = 0;
    int paid = 0, paidSum = 0;
    int unpaid = 0, unpaidSum = 0;
    int overdue = 0, overdueSum = 0;    // сума вже з подвоєнням
    int appealed = 0, appealedSum = 0;
    std::vector<StatRow> byType;        // за статтями
    std::vector<StatRow> byDriver;      // водії з найбільшою кількістю порушень
};

class Registry {
public:
    explicit Registry(Database& database) : db(database) {}

    bool CreateTables();
    bool IsEmpty();
    bool FillDemoData();
    std::string Today();                // поточна дата РРРР-ММ-ДД
    const std::string& Error() const { return error; }

    // водії
    std::vector<Driver> GetDrivers();
    bool AddDriver(Driver& d);
    bool UpdateDriver(const Driver& d);
    bool DeleteDriver(int id);

    // транспортні засоби
    std::vector<Vehicle> GetVehicles();
    bool AddVehicle(Vehicle& v);
    bool UpdateVehicle(const Vehicle& v);
    bool DeleteVehicle(int id);

    // види порушень
    std::vector<ViolationType> GetTypes();
    bool AddType(ViolationType& t);
    bool UpdateType(const ViolationType& t);
    bool DeleteType(int id);

    // інспектори
    std::vector<Inspector> GetInspectors();
    bool AddInspector(Inspector& i);
    bool UpdateInspector(const Inspector& i);
    bool DeleteInspector(int id);

    // порушення
    std::vector<Violation> GetViolations(const ViolationFilter& filter);
    bool AddViolation(Violation& v);
    bool UpdateViolation(Violation& v);
    bool DeleteViolation(int id);
    bool MarkPaid(int id);
    std::string NextDocNumber();
    StatRow UnpaidOfDriver(int driverId);

    // статистика
    Statistics GetStatistics(const std::string& dateFrom, const std::string& dateTo);

private:
    bool Fail();                        // зрозуміле повідомлення про помилку SQLite
    bool Run(Query& q);                 // виконати запит і обробити помилку

    Database& db;
    std::string error;
};
