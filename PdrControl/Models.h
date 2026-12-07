#pragma once
// Models.h — сутності предметної області (відповідають таблицям бази даних)
#include <string>

// Водій — особа, яка має посвідчення водія
struct Driver {
    int id = 0;
    std::string lastName;
    std::string firstName;
    std::string middleName;
    std::string birthDate;      // РРРР-ММ-ДД
    std::string licenseNo;      // серія і номер посвідчення, наприклад АВС123456
    std::string phone;
    std::string address;
    int violations = 0;         // кількість зафіксованих порушень (рахується запитом)

    std::string FullName() const;
};

// Транспортний засіб
struct Vehicle {
    int id = 0;
    std::string plate;          // номерний знак, наприклад АА1234ВК
    std::string brand;
    std::string model;
    std::string color;
    int year = 0;
    int ownerId = 0;            // власник (таблиця drivers)
    std::string ownerName;      // для відображення в таблиці

    std::string Title() const;  // "АА1234ВК – Toyota Corolla"
};

// Вид порушення зі статтею КУпАП і розміром штрафу
struct ViolationType {
    int id = 0;
    std::string article;        // наприклад "122 ч.1"
    std::string title;          // опис порушення
    int fine = 0;               // штраф, грн

    std::string Title() const;  // "122 ч.1 – опис"
};

// Інспектор патрульної поліції, який зафіксував порушення
// Інспектор патрульної поліції, який виніс постанову.
// За ст. 283 КУпАП у постанові зазначається посадова особа, яка її винесла,
// тому кожна постанова в системі прив'язана до інспектора.
struct Inspector {
    int id = 0;
    std::string fullName;
    std::string rank;           // спеціальне звання
    std::string badgeNo;        // номер жетона
    std::string unit;           // підрозділ
    int violations = 0;         // кількість винесених постанов
    int fineSum = 0;            // сума штрафів за постановами
    int paid = 0;               // скільки з них сплачено
    std::string lastDate;       // дата останньої постанови
};

// Стан штрафу
enum ViolationStatus {
    STATUS_UNPAID = 0,          // не сплачено
    STATUS_PAID = 1,            // сплачено
    STATUS_APPEALED = 2         // оскаржено
};

// Зафіксоване порушення (постанова)
struct Violation {
    int id = 0;
    std::string docNo;          // номер постанови
    std::string date;           // РРРР-ММ-ДД
    std::string time;           // ГГ:ХХ
    std::string place;
    int driverId = 0;
    int vehicleId = 0;
    int typeId = 0;
    int inspectorId = 0;
    int fine = 0;               // штраф на момент фіксації, грн
    int status = STATUS_UNPAID;
    std::string payDate;        // дата оплати
    std::string note;
    bool overdue = false;       // не сплачено понад 15 днів

    // поля для відображення (з інших таблиць)
    std::string driverName;
    std::string plate;
    std::string article;
    std::string typeTitle;
    std::string inspectorName;

    int AmountDue() const;          // сума до сплати з урахуванням подвоєння
    std::string StatusText() const; // стан текстом
};
