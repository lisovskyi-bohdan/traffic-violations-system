// Registry.cpp — запити до бази даних
#include "Registry.h"
#include <algorithm>
#include <ctime>
#include "Validator.h"

// ---------- структура бази даних ----------

bool Registry::CreateTables()
{
    const char* sql =
        "CREATE TABLE IF NOT EXISTS drivers ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " last_name TEXT NOT NULL,"
        " first_name TEXT NOT NULL,"
        " middle_name TEXT NOT NULL DEFAULT '',"
        " birth_date TEXT NOT NULL,"
        " license_no TEXT NOT NULL UNIQUE,"
        " phone TEXT NOT NULL DEFAULT '',"
        " address TEXT NOT NULL DEFAULT '');"

        "CREATE TABLE IF NOT EXISTS vehicles ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " plate TEXT NOT NULL UNIQUE,"
        " brand TEXT NOT NULL,"
        " model TEXT NOT NULL DEFAULT '',"
        " color TEXT NOT NULL DEFAULT '',"
        " year INTEGER NOT NULL,"
        " owner_id INTEGER NOT NULL REFERENCES drivers(id));"

        "CREATE TABLE IF NOT EXISTS violation_types ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " article TEXT NOT NULL,"
        " title TEXT NOT NULL,"
        " fine INTEGER NOT NULL CHECK (fine > 0));"

        "CREATE TABLE IF NOT EXISTS inspectors ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " full_name TEXT NOT NULL,"
        " rank TEXT NOT NULL DEFAULT '',"
        " badge_no TEXT NOT NULL UNIQUE,"
        " unit TEXT NOT NULL DEFAULT '');"

        "CREATE TABLE IF NOT EXISTS violations ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " doc_no TEXT NOT NULL UNIQUE,"
        " v_date TEXT NOT NULL,"
        " v_time TEXT NOT NULL,"
        " place TEXT NOT NULL,"
        " driver_id INTEGER NOT NULL REFERENCES drivers(id),"
        " vehicle_id INTEGER NOT NULL REFERENCES vehicles(id),"
        " type_id INTEGER NOT NULL REFERENCES violation_types(id),"
        " inspector_id INTEGER NOT NULL REFERENCES inspectors(id),"
        " fine INTEGER NOT NULL CHECK (fine > 0),"
        " status INTEGER NOT NULL DEFAULT 0 CHECK (status IN (0, 1, 2)),"
        " pay_date TEXT NOT NULL DEFAULT '',"
        " note TEXT NOT NULL DEFAULT '');"

        "CREATE INDEX IF NOT EXISTS idx_violations_date ON violations(v_date);"
        "CREATE INDEX IF NOT EXISTS idx_violations_driver ON violations(driver_id);";

    if (!db.Exec(sql))
        return Fail();

    // база, створена попередньою версією програми, не має поля rank — додаємо його
    bool hasRank = false;
    {
        Query columns(db, "PRAGMA table_info(inspectors)");
        while (columns.Next())
            if (columns.GetText(1) == "rank")
                hasRank = true;
    }
    if (!hasRank && !db.Exec("ALTER TABLE inspectors ADD COLUMN rank TEXT NOT NULL DEFAULT '';"))
        return Fail();
    return true;
}

bool Registry::IsEmpty()
{
    Query q(db, "SELECT (SELECT COUNT(*) FROM drivers) + (SELECT COUNT(*) FROM violation_types)");
    return q.Next() && q.GetInt(0) == 0;
}

std::string Registry::Today()
{
    // поточна дата за годинником комп'ютера; функцію date('now', 'localtime') не використано,
    // бо бібліотека winsqlite3 у складі Windows не підтримує модифікатор localtime
    std::time_t now = std::time(nullptr);
    std::tm local = {};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[16] = {};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &local);
    return buffer;
}

bool Registry::Fail()
{
    const std::string& text = db.Error();
    if (text.find("UNIQUE") != std::string::npos)
        error = "Запис з таким номером уже є в базі даних.";
    else if (text.find("FOREIGN KEY") != std::string::npos)
        error = "Запис не можна видалити, бо на нього посилаються інші записи.";
    else if (text.find("CHECK") != std::string::npos)
        error = "Значення не відповідає обмеженням бази даних.";
    else
        error = "Помилка бази даних: " + text;
    return false;
}

bool Registry::Run(Query& q)
{
    if (!q.IsValid() || !q.Execute())
        return Fail();
    return true;
}

// ---------- водії ----------

std::vector<Driver> Registry::GetDrivers()
{
    std::vector<Driver> list;
    Query q(db,
        "SELECT d.id, d.last_name, d.first_name, d.middle_name, d.birth_date, d.license_no, d.phone, d.address,"
        " (SELECT COUNT(*) FROM violations v WHERE v.driver_id = d.id)"
        " FROM drivers d ORDER BY d.last_name, d.first_name");
    while (q.Next()) {
        Driver d;
        d.id = q.GetInt(0);
        d.lastName = q.GetText(1);
        d.firstName = q.GetText(2);
        d.middleName = q.GetText(3);
        d.birthDate = q.GetText(4);
        d.licenseNo = q.GetText(5);
        d.phone = q.GetText(6);
        d.address = q.GetText(7);
        d.violations = q.GetInt(8);
        list.push_back(d);
    }
    return list;
}

bool Registry::AddDriver(Driver& d)
{
    Query q(db, "INSERT INTO drivers (last_name, first_name, middle_name, birth_date, license_no, phone, address)"
                " VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7)");
    q.Bind(1, d.lastName);
    q.Bind(2, d.firstName);
    q.Bind(3, d.middleName);
    q.Bind(4, d.birthDate);
    q.Bind(5, d.licenseNo);
    q.Bind(6, d.phone);
    q.Bind(7, d.address);
    if (!Run(q))
        return false;
    d.id = (int)db.LastInsertId();
    return true;
}

bool Registry::UpdateDriver(const Driver& d)
{
    Query q(db, "UPDATE drivers SET last_name = ?1, first_name = ?2, middle_name = ?3, birth_date = ?4,"
                " license_no = ?5, phone = ?6, address = ?7 WHERE id = ?8");
    q.Bind(1, d.lastName);
    q.Bind(2, d.firstName);
    q.Bind(3, d.middleName);
    q.Bind(4, d.birthDate);
    q.Bind(5, d.licenseNo);
    q.Bind(6, d.phone);
    q.Bind(7, d.address);
    q.Bind(8, d.id);
    return Run(q);
}

bool Registry::DeleteDriver(int id)
{
    Query q(db, "DELETE FROM drivers WHERE id = ?1");
    q.Bind(1, id);
    return Run(q);
}

// ---------- транспортні засоби ----------

std::vector<Vehicle> Registry::GetVehicles()
{
    std::vector<Vehicle> list;
    Query q(db,
        "SELECT v.id, v.plate, v.brand, v.model, v.color, v.year, v.owner_id,"
        " d.last_name || ' ' || d.first_name"
        " FROM vehicles v JOIN drivers d ON d.id = v.owner_id ORDER BY v.plate");
    while (q.Next()) {
        Vehicle v;
        v.id = q.GetInt(0);
        v.plate = q.GetText(1);
        v.brand = q.GetText(2);
        v.model = q.GetText(3);
        v.color = q.GetText(4);
        v.year = q.GetInt(5);
        v.ownerId = q.GetInt(6);
        v.ownerName = q.GetText(7);
        list.push_back(v);
    }
    return list;
}

bool Registry::AddVehicle(Vehicle& v)
{
    Query q(db, "INSERT INTO vehicles (plate, brand, model, color, year, owner_id) VALUES (?1, ?2, ?3, ?4, ?5, ?6)");
    q.Bind(1, v.plate);
    q.Bind(2, v.brand);
    q.Bind(3, v.model);
    q.Bind(4, v.color);
    q.Bind(5, v.year);
    q.Bind(6, v.ownerId);
    if (!Run(q))
        return false;
    v.id = (int)db.LastInsertId();
    return true;
}

bool Registry::UpdateVehicle(const Vehicle& v)
{
    Query q(db, "UPDATE vehicles SET plate = ?1, brand = ?2, model = ?3, color = ?4, year = ?5, owner_id = ?6"
                " WHERE id = ?7");
    q.Bind(1, v.plate);
    q.Bind(2, v.brand);
    q.Bind(3, v.model);
    q.Bind(4, v.color);
    q.Bind(5, v.year);
    q.Bind(6, v.ownerId);
    q.Bind(7, v.id);
    return Run(q);
}

bool Registry::DeleteVehicle(int id)
{
    Query q(db, "DELETE FROM vehicles WHERE id = ?1");
    q.Bind(1, id);
    return Run(q);
}

// ---------- види порушень ----------

std::vector<ViolationType> Registry::GetTypes()
{
    std::vector<ViolationType> list;
    Query q(db, "SELECT id, article, title, fine FROM violation_types ORDER BY article, id");
    while (q.Next()) {
        ViolationType t;
        t.id = q.GetInt(0);
        t.article = q.GetText(1);
        t.title = q.GetText(2);
        t.fine = q.GetInt(3);
        list.push_back(t);
    }
    return list;
}

bool Registry::AddType(ViolationType& t)
{
    Query q(db, "INSERT INTO violation_types (article, title, fine) VALUES (?1, ?2, ?3)");
    q.Bind(1, t.article);
    q.Bind(2, t.title);
    q.Bind(3, t.fine);
    if (!Run(q))
        return false;
    t.id = (int)db.LastInsertId();
    return true;
}

bool Registry::UpdateType(const ViolationType& t)
{
    Query q(db, "UPDATE violation_types SET article = ?1, title = ?2, fine = ?3 WHERE id = ?4");
    q.Bind(1, t.article);
    q.Bind(2, t.title);
    q.Bind(3, t.fine);
    q.Bind(4, t.id);
    return Run(q);
}

bool Registry::DeleteType(int id)
{
    Query q(db, "DELETE FROM violation_types WHERE id = ?1");
    q.Bind(1, id);
    return Run(q);
}

// ---------- інспектори ----------

std::vector<Inspector> Registry::GetInspectors()
{
    std::vector<Inspector> list;
    // разом з даними інспектора рахуються результати його роботи
    Query q(db,
        "SELECT i.id, i.full_name, i.rank, i.badge_no, i.unit, COUNT(v.id), IFNULL(SUM(v.fine), 0),"
        " IFNULL(SUM(v.status = 1), 0), IFNULL(MAX(v.v_date), '')"
        " FROM inspectors i LEFT JOIN violations v ON v.inspector_id = i.id"
        " GROUP BY i.id ORDER BY COUNT(v.id) DESC, i.full_name");
    while (q.Next()) {
        Inspector i;
        i.id = q.GetInt(0);
        i.fullName = q.GetText(1);
        i.rank = q.GetText(2);
        i.badgeNo = q.GetText(3);
        i.unit = q.GetText(4);
        i.violations = q.GetInt(5);
        i.fineSum = q.GetInt(6);
        i.paid = q.GetInt(7);
        i.lastDate = q.GetText(8);
        list.push_back(i);
    }
    return list;
}

bool Registry::AddInspector(Inspector& i)
{
    Query q(db, "INSERT INTO inspectors (full_name, rank, badge_no, unit) VALUES (?1, ?2, ?3, ?4)");
    q.Bind(1, i.fullName);
    q.Bind(2, i.rank);
    q.Bind(3, i.badgeNo);
    q.Bind(4, i.unit);
    if (!Run(q))
        return false;
    i.id = (int)db.LastInsertId();
    return true;
}

bool Registry::UpdateInspector(const Inspector& i)
{
    Query q(db, "UPDATE inspectors SET full_name = ?1, rank = ?2, badge_no = ?3, unit = ?4 WHERE id = ?5");
    q.Bind(1, i.fullName);
    q.Bind(2, i.rank);
    q.Bind(3, i.badgeNo);
    q.Bind(4, i.unit);
    q.Bind(5, i.id);
    return Run(q);
}

bool Registry::DeleteInspector(int id)
{
    Query q(db, "DELETE FROM inspectors WHERE id = ?1");
    q.Bind(1, id);
    return Run(q);
}

// ---------- порушення ----------

std::vector<Violation> Registry::GetViolations(const ViolationFilter& filter)
{
    std::vector<Violation> list;
    Query q(db,
        "SELECT v.id, v.doc_no, v.v_date, v.v_time, v.place, v.driver_id, v.vehicle_id, v.type_id,"
        " v.inspector_id, v.fine, v.status, v.pay_date, v.note,"
        " d.last_name || ' ' || d.first_name || ' ' || d.middle_name,"
        " t.plate, vt.article, vt.title, i.full_name,"
        " CASE WHEN v.status = 0 AND julianday(?1) - julianday(v.v_date) > 15 THEN 1 ELSE 0 END"
        " FROM violations v"
        " JOIN drivers d ON d.id = v.driver_id"
        " JOIN vehicles t ON t.id = v.vehicle_id"
        " JOIN violation_types vt ON vt.id = v.type_id"
        " JOIN inspectors i ON i.id = v.inspector_id"
        " WHERE (?2 = '' OR v.v_date >= ?2) AND (?3 = '' OR v.v_date <= ?3)"
        " AND (?4 < 0 OR v.status = ?4) AND (?5 = 0 OR v.driver_id = ?5) AND (?6 = 0 OR v.inspector_id = ?6)"
        " ORDER BY v.v_date DESC, v.v_time DESC");
    q.Bind(1, Today());
    q.Bind(2, filter.dateFrom);
    q.Bind(3, filter.dateTo);
    q.Bind(4, filter.status);
    q.Bind(5, filter.driverId);
    q.Bind(6, filter.inspectorId);
    while (q.Next()) {
        Violation v;
        v.id = q.GetInt(0);
        v.docNo = q.GetText(1);
        v.date = q.GetText(2);
        v.time = q.GetText(3);
        v.place = q.GetText(4);
        v.driverId = q.GetInt(5);
        v.vehicleId = q.GetInt(6);
        v.typeId = q.GetInt(7);
        v.inspectorId = q.GetInt(8);
        v.fine = q.GetInt(9);
        v.status = q.GetInt(10);
        v.payDate = q.GetText(11);
        v.note = q.GetText(12);
        v.driverName = q.GetText(13);
        v.plate = q.GetText(14);
        v.article = q.GetText(15);
        v.typeTitle = q.GetText(16);
        v.inspectorName = q.GetText(17);
        v.overdue = q.GetInt(18) == 1;
        list.push_back(v);
    }
    return list;
}

bool Registry::AddViolation(Violation& v)
{
    if (v.status == STATUS_PAID && v.payDate.empty())
        v.payDate = Today();
    if (v.status != STATUS_PAID)
        v.payDate.clear();
    Query q(db,
        "INSERT INTO violations (doc_no, v_date, v_time, place, driver_id, vehicle_id, type_id, inspector_id,"
        " fine, status, pay_date, note) VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12)");
    q.Bind(1, v.docNo);
    q.Bind(2, v.date);
    q.Bind(3, v.time);
    q.Bind(4, v.place);
    q.Bind(5, v.driverId);
    q.Bind(6, v.vehicleId);
    q.Bind(7, v.typeId);
    q.Bind(8, v.inspectorId);
    q.Bind(9, v.fine);
    q.Bind(10, v.status);
    q.Bind(11, v.payDate);
    q.Bind(12, v.note);
    if (!Run(q))
        return false;
    v.id = (int)db.LastInsertId();
    return true;
}

bool Registry::UpdateViolation(Violation& v)
{
    if (v.status == STATUS_PAID && v.payDate.empty())
        v.payDate = Today();
    if (v.status != STATUS_PAID)
        v.payDate.clear();
    Query q(db,
        "UPDATE violations SET doc_no = ?1, v_date = ?2, v_time = ?3, place = ?4, driver_id = ?5,"
        " vehicle_id = ?6, type_id = ?7, inspector_id = ?8, fine = ?9, status = ?10, pay_date = ?11,"
        " note = ?12 WHERE id = ?13");
    q.Bind(1, v.docNo);
    q.Bind(2, v.date);
    q.Bind(3, v.time);
    q.Bind(4, v.place);
    q.Bind(5, v.driverId);
    q.Bind(6, v.vehicleId);
    q.Bind(7, v.typeId);
    q.Bind(8, v.inspectorId);
    q.Bind(9, v.fine);
    q.Bind(10, v.status);
    q.Bind(11, v.payDate);
    q.Bind(12, v.note);
    q.Bind(13, v.id);
    return Run(q);
}

bool Registry::DeleteViolation(int id)
{
    Query q(db, "DELETE FROM violations WHERE id = ?1");
    q.Bind(1, id);
    return Run(q);
}

bool Registry::MarkPaid(int id)
{
    Query q(db, "UPDATE violations SET status = 1, pay_date = ?2 WHERE id = ?1");
    q.Bind(1, id);
    q.Bind(2, Today());
    return Run(q);
}

std::string Registry::NextDocNumber()
{
    // формат номера: ПДР-РРРР-NNNN, нумерація в межах року
    std::string prefix = "ПДР-" + Today().substr(0, 4) + "-";
    int number = 1;
    Query count(db, "SELECT COUNT(*) FROM violations WHERE doc_no LIKE ?1");
    count.Bind(1, prefix + "%");
    if (count.Next())
        number = count.GetInt(0) + 1;
    while (true) {
        std::string digits = std::to_string(number);
        while (digits.size() < 4)
            digits = "0" + digits;
        std::string doc = prefix + digits;
        Query check(db, "SELECT 1 FROM violations WHERE doc_no = ?1");
        check.Bind(1, doc);
        if (!check.Next())
            return doc;
        ++number;
    }
}

StatRow Registry::UnpaidOfDriver(int driverId)
{
    StatRow row;
    Query q(db, "SELECT COUNT(*), IFNULL(SUM(fine), 0) FROM violations WHERE driver_id = ?1 AND status = 0");
    q.Bind(1, driverId);
    if (q.Next()) {
        row.count = q.GetInt(0);
        row.sum = q.GetInt(1);
    }
    return row;
}

// ---------- статистика ----------

Statistics Registry::GetStatistics(const std::string& dateFrom, const std::string& dateTo)
{
    Statistics s;
    std::string today = Today();

    Query total(db,
        "SELECT COUNT(*), IFNULL(SUM(fine), 0),"
        " IFNULL(SUM(status = 1), 0), IFNULL(SUM(CASE WHEN status = 1 THEN fine ELSE 0 END), 0),"
        " IFNULL(SUM(status = 0), 0), IFNULL(SUM(CASE WHEN status = 0 THEN fine ELSE 0 END), 0),"
        " IFNULL(SUM(status = 2), 0), IFNULL(SUM(CASE WHEN status = 2 THEN fine ELSE 0 END), 0),"
        " IFNULL(SUM(status = 0 AND julianday(?1) - julianday(v_date) > 15), 0),"
        " IFNULL(SUM(CASE WHEN status = 0 AND julianday(?1) - julianday(v_date) > 15 THEN fine * 2 ELSE 0 END), 0)"
        " FROM violations WHERE v_date BETWEEN ?2 AND ?3");
    total.Bind(1, today);
    total.Bind(2, dateFrom);
    total.Bind(3, dateTo);
    if (total.Next()) {
        s.total = total.GetInt(0);
        s.totalSum = total.GetInt(1);
        s.paid = total.GetInt(2);
        s.paidSum = total.GetInt(3);
        s.unpaid = total.GetInt(4);
        s.unpaidSum = total.GetInt(5);
        s.appealed = total.GetInt(6);
        s.appealedSum = total.GetInt(7);
        s.overdue = total.GetInt(8);
        s.overdueSum = total.GetInt(9);
    }

    Query types(db,
        "SELECT vt.article, vt.title, COUNT(*), SUM(v.fine) FROM violations v"
        " JOIN violation_types vt ON vt.id = v.type_id"
        " WHERE v.v_date BETWEEN ?1 AND ?2"
        " GROUP BY v.type_id ORDER BY COUNT(*) DESC, SUM(v.fine) DESC");
    types.Bind(1, dateFrom);
    types.Bind(2, dateTo);
    while (types.Next()) {
        StatRow row;
        row.name = types.GetText(0);
        row.details = types.GetText(1);
        row.count = types.GetInt(2);
        row.sum = types.GetInt(3);
        s.byType.push_back(row);
    }

    Query drivers(db,
        "SELECT d.last_name || ' ' || d.first_name, d.license_no, COUNT(*), SUM(v.fine) FROM violations v"
        " JOIN drivers d ON d.id = v.driver_id"
        " WHERE v.v_date BETWEEN ?1 AND ?2"
        " GROUP BY v.driver_id ORDER BY COUNT(*) DESC, SUM(v.fine) DESC LIMIT 5");
    drivers.Bind(1, dateFrom);
    drivers.Bind(2, dateTo);
    while (drivers.Next()) {
        StatRow row;
        row.name = drivers.GetText(0);
        row.details = drivers.GetText(1);
        row.count = drivers.GetInt(2);
        row.sum = drivers.GetInt(3);
        s.byDriver.push_back(row);
    }
    return s;
}

// ---------- початкові дані для демонстрації ----------

// Простий генератор псевдовипадкових чисел із фіксованим початковим значенням:
// при кожному створенні бази виходять однакові дані
class DemoRandom {
public:
    int Next(int count)
    {
        state = state * 1103515245u + 12345u;
        return (int)((state >> 16) % (unsigned)count);
    }
private:
    unsigned state = 20261123u;
};

static std::string Digits(int value, int width)
{
    std::string text = std::to_string(value);
    while ((int)text.size() < width)
        text = "0" + text;
    return text;
}

bool Registry::FillDemoData()
{
    if (!db.Exec("BEGIN;"))
        return Fail();
    DemoRandom rnd;
    std::string today = Today();

    // ---- види порушень (статті КУпАП і розміри штрафів станом на 2026 рік)
    struct DemoType { const char* article; const char* title; int fine; int weight; };
    DemoType typeData[] = {
        { "121 ч.1", "Керування транспортним засобом з технічними несправностями", 340, 4 },
        { "121 ч.5", "Керування без пристебнутого ременя безпеки", 510, 14 },
        { "121 ч.10", "Порушення правил перевезення дітей", 510, 3 },
        { "121-3 ч.1", "Керування без номерного знака або з невідповідним знаком", 1190, 2 },
        { "122 ч.1", "Перевищення швидкості більш як на 20 км/год", 340, 30 },
        { "122 ч.1", "Порушення правил зупинки або стоянки", 340, 24 },
        { "122 ч.1", "Порушення вимог дорожніх знаків і розмітки", 340, 14 },
        { "122 ч.1", "Ненадання переваги пішоходу на пішохідному переході", 340, 8 },
        { "122 ч.1", "Рух по тротуару або пішохідній доріжці", 340, 3 },
        { "122 ч.2", "Проїзд на заборонний сигнал світлофора", 510, 10 },
        { "122 ч.2", "Порушення правил обгону", 510, 4 },
        { "122 ч.2", "Недотримання безпечної дистанції", 510, 5 },
        { "122 ч.3", "Порушення, що створили аварійну обстановку", 680, 3 },
        { "122 ч.4", "Перевищення швидкості більш як на 50 км/год", 1700, 5 },
        { "122-2 ч.1", "Невиконання вимоги поліцейського про зупинку", 153, 1 },
        { "122-4", "Залишення місця дорожньо-транспортної пригоди", 3400, 1 },
        { "124", "Порушення ПДР, що спричинило пошкодження транспортних засобів", 850, 3 },
        { "125", "Інші порушення Правил дорожнього руху", 51, 4 },
        { "126 ч.1", "Керування без посвідчення водія при собі", 425, 6 },
        { "126 ч.1", "Керування без поліса обов'язкового страхування", 425, 4 },
        { "126 ч.2", "Керування особою, яка не має права керування", 3400, 2 },
        { "130 ч.1", "Керування у стані сп'яніння", 17000, 2 },
    };
    std::vector<ViolationType> types;
    int totalWeight = 0;
    for (const DemoType& d : typeData) {
        ViolationType t{ 0, d.article, d.title, d.fine };
        AddType(t);
        types.push_back(t);
        totalWeight += d.weight;
    }

    // ---- інспектори
    Inspector inspectorData[] = {
        { 0, "Петренко Сергій Васильович", "лейтенант поліції", "0104527", "УПП в м. Києві" },
        { 0, "Гончаренко Ірина Олегівна", "старший лейтенант поліції", "0118803", "УПП в м. Києві" },
        { 0, "Руденко Максим Ігорович", "сержант поліції", "0123915", "УПП в Київській області" },
        { 0, "Мартинюк Олексій Петрович", "капітан поліції", "0109342", "УПП в м. Києві" },
        { 0, "Захарченко Дарина Сергіївна", "старший сержант поліції", "0131276", "УПП в м. Києві" },
        { 0, "Білоус Андрій Романович", "молодший лейтенант поліції", "0127718", "УПП в Київській області" },
        { 0, "Яковенко Владислав Ігорович", "капрал поліції", "0135590", "УПП в м. Києві" },
        { 0, "Савчук Ольга Миколаївна", "лейтенант поліції", "0112264", "УПП в Київській області" },
    };
    std::vector<Inspector> inspectors;
    for (Inspector& i : inspectorData) {
        AddInspector(i);
        inspectors.push_back(i);
    }

    // ---- водії
    const char* lastNames[] = { "Коваленко", "Шевчук", "Бондаренко", "Ткаченко", "Кравченко", "Олійник",
        "Мельник", "Коваль", "Лисенко", "Марченко", "Руденко", "Савченко", "Петренко", "Клименко", "Павленко",
        "Левченко", "Харченко", "Гончаренко", "Литвиненко", "Поліщук", "Ковальчук", "Остапчук", "Карпенко",
        "Василенко", "Демченко", "Ярошенко", "Іваненко", "Кузьменко", "Сидоренко", "Панченко" };
    const char* maleNames[] = { "Андрій", "Олександр", "Дмитро", "Сергій", "Іван", "Максим", "Олег", "Віктор",
        "Богдан", "Михайло", "Роман", "Василь", "Артем", "Денис", "Ярослав" };
    const char* femaleNames[] = { "Олена", "Марія", "Наталія", "Ірина", "Оксана", "Тетяна", "Анна",
        "Світлана", "Катерина", "Дарина" };
    const char* fathers[][2] = { { "Миколайович", "Миколаївна" }, { "Петрович", "Петрівна" },
        { "Сергійович", "Сергіївна" }, { "Олександрович", "Олександрівна" }, { "Іванович", "Іванівна" },
        { "Васильович", "Василівна" }, { "Андрійович", "Андріївна" }, { "Володимирович", "Володимирівна" },
        { "Юрійович", "Юріївна" }, { "Віталійович", "Віталіївна" } };
    const char* series[] = { "АХА", "ВХК", "КХА", "АВС", "ВХА", "КХВ", "АХК", "ВХС", "АНЕ", "КХЕ" };
    const char* operators[] = { "50", "66", "67", "68", "73", "93", "97", "98", "99", "63" };
    const char* towns[] = { "м. Київ", "м. Київ", "м. Київ", "м. Київ", "м. Бровари", "м. Ірпінь",
        "м. Бориспіль", "м. Вишневе", "м. Буча" };
    const char* streets[] = { "вул. Садова", "просп. Науки", "вул. Липова", "вул. Лісова", "вул. Соборна",
        "вул. Шкільна", "вул. Озерна", "вул. Тепла", "вул. Квіткова", "вул. Зелена", "просп. Миру",
        "вул. Центральна", "вул. Сонячна", "вул. Набережна" };
    const int DRIVER_COUNT = 40;
    std::vector<Driver> drivers;
    for (int n = 0; n < DRIVER_COUNT; ++n) {
        bool female = rnd.Next(3) == 0;
        Driver d;
        d.lastName = lastNames[(n * 7 + rnd.Next(3)) % 30];
        d.firstName = female ? femaleNames[rnd.Next(10)] : maleNames[rnd.Next(15)];
        d.middleName = fathers[rnd.Next(10)][female ? 1 : 0];
        d.birthDate = std::to_string(1962 + rnd.Next(44)) + "-" + Digits(1 + rnd.Next(12), 2) + "-" +
                      Digits(1 + rnd.Next(28), 2);
        d.licenseNo = std::string(series[rnd.Next(10)]) + std::to_string((123457 + n * 21613) % 900000 + 100000);
        d.phone = "+380" + std::string(operators[rnd.Next(10)]) + std::to_string(1000000 + (n * 7919 + 13) % 9000000);
        std::string address = std::string(towns[rnd.Next(9)]) + ", " + streets[rnd.Next(14)] + ", " +
                              std::to_string(1 + rnd.Next(120));
        if (rnd.Next(2) == 0)
            address += ", кв. " + std::to_string(1 + rnd.Next(150));
        d.address = address;
        AddDriver(d);
        drivers.push_back(d);
    }

    // ---- транспортні засоби: у кожного водія один, у кожного четвертого — два
    const char* cars[][2] = { { "Toyota", "Corolla" }, { "Toyota", "Camry" }, { "Toyota", "RAV4" },
        { "Volkswagen", "Golf" }, { "Volkswagen", "Passat" }, { "Volkswagen", "Polo" }, { "Skoda", "Octavia" },
        { "Skoda", "Fabia" }, { "Skoda", "Superb" }, { "Renault", "Logan" }, { "Renault", "Duster" },
        { "Hyundai", "Tucson" }, { "Hyundai", "Accent" }, { "Kia", "Rio" }, { "Kia", "Sportage" },
        { "Nissan", "Leaf" }, { "Nissan", "Qashqai" }, { "Mazda", "6" }, { "Mazda", "CX-5" },
        { "Daewoo", "Lanos" }, { "Ford", "Focus" }, { "Chevrolet", "Aveo" }, { "BMW", "X5" },
        { "Mercedes-Benz", "E 220" }, { "Audi", "A4" }, { "Tesla", "Model 3" }, { "Mitsubishi", "Outlander" },
        { "Honda", "CR-V" }, { "Peugeot", "3008" }, { "Opel", "Astra" } };
    const char* colors[] = { "білий", "чорний", "сірий", "срібний", "синій", "червоний", "зелений",
        "бежевий", "коричневий" };
    const char* regions[] = { "АА", "КА", "АА", "КА", "АІ", "КІ", "ВС", "АХ", "ВН", "АЕ" };
    const char* letters[] = { "А", "В", "Е", "І", "К", "М", "Н", "О", "Р", "С", "Т", "Х" };
    std::vector<Vehicle> vehicles;
    std::vector<std::vector<int>> owned(DRIVER_COUNT);     // номери авто кожного водія
    int plateNo = 0;
    for (int n = 0; n < DRIVER_COUNT; ++n) {
        int count = (n % 4 == 3) ? 2 : 1;
        for (int c = 0; c < count; ++c, ++plateNo) {
            int car = rnd.Next(30);
            Vehicle v;
            v.plate = std::string(regions[rnd.Next(10)]) + std::to_string(1000 + (plateNo * 389 + 17) % 9000) +
                      letters[rnd.Next(12)] + letters[rnd.Next(12)];
            v.brand = cars[car][0];
            v.model = cars[car][1];
            v.color = colors[rnd.Next(9)];
            v.year = 2004 + rnd.Next(22);
            v.ownerId = drivers[n].id;
            AddVehicle(v);
            owned[n].push_back((int)vehicles.size());
            vehicles.push_back(v);
        }
    }

    // ---- постанови за останні 11 місяців
    const char* places[] = { "м. Київ, просп. Берестейський, 67", "м. Київ, вул. Велика Васильківська, 100",
        "м. Київ, Кільцева дорога, 12 км", "м. Київ, вул. Хрещатик, 24", "м. Київ, Південний міст",
        "м. Київ, просп. Бажана, 10", "м. Київ, вул. Антоновича, 50", "м. Київ, Набережне шосе",
        "м. Київ, Столичне шосе, 5", "м. Київ, вул. Січових Стрільців, 3", "м. Київ, просп. Науки, 30",
        "м. Київ, Харківське шосе, 175", "м. Київ, вул. Здолбунівська, 7", "м. Київ, просп. Соборності, 15",
        "м. Київ, Московський міст", "м. Бровари, бульв. Незалежності, 4", "м. Ірпінь, вул. Соборна, 120",
        "Київська обл., автодорога М-06, 21 км", "м. Вишневе, вул. Святошинська, 2", "м. Бориспіль, вул. Київський шлях, 80" };
    const char* appealNotes[] = { "Подано скаргу до суду", "Подано скаргу керівнику підрозділу" };
    const int VIOLATION_COUNT = 220;
    std::vector<Violation> list;
    for (int n = 0; n < VIOLATION_COUNT; ++n) {
        int daysAgo = 1 + rnd.Next(330);
        // вид порушення вибирається з урахуванням того, наскільки воно поширене
        int pick = rnd.Next(totalWeight), type = 0;
        while (pick >= typeData[type].weight) {
            pick -= typeData[type].weight;
            ++type;
        }
        // приблизно третина порушень припадає на кількох «постійних» порушників
        int driver = rnd.Next(100) < 30 ? rnd.Next(8) : rnd.Next(DRIVER_COUNT);
        const std::vector<int>& cars2 = owned[driver];
        int vehicle = cars2[rnd.Next((int)cars2.size())];

        Violation v;
        v.date = Validator::AddDays(today, -daysAgo);
        v.time = Digits(6 + rnd.Next(17), 2) + ":" + Digits(rnd.Next(60), 2);
        v.place = places[rnd.Next(20)];
        v.driverId = drivers[driver].id;
        v.vehicleId = vehicles[vehicle].id;
        v.typeId = types[type].id;
        v.inspectorId = inspectors[rnd.Next(8)].id;
        v.fine = types[type].fine;
        int chance = rnd.Next(100);
        int paidShare = daysAgo > 20 ? 80 : 40;
        int appealShare = daysAgo > 20 ? 8 : 5;
        if (chance < paidShare) {
            v.status = STATUS_PAID;
            int payAfter = 1 + rnd.Next(15);
            v.payDate = Validator::AddDays(v.date, payAfter < daysAgo ? payAfter : daysAgo);
        } else if (chance < paidShare + appealShare) {
            v.status = STATUS_APPEALED;
            v.note = appealNotes[rnd.Next(2)];
        } else {
            v.status = STATUS_UNPAID;
        }
        list.push_back(v);
    }
    // номери постанов присвоюються за датою, окремо в кожному році
    std::sort(list.begin(), list.end(), [](const Violation& a, const Violation& b) {
        return a.date + a.time < b.date + b.time;
    });
    std::string year;
    int number = 0;
    for (Violation& v : list) {
        if (v.date.substr(0, 4) != year) {
            year = v.date.substr(0, 4);
            number = 0;
        }
        v.docNo = "ПДР-" + year + "-" + Digits(++number, 4);
        AddViolation(v);
    }

    if (!db.Exec("COMMIT;"))
        return Fail();
    return true;
}
