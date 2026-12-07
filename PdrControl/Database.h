#pragma once
// Database.h — робота з файлом бази даних SQLite
// Використано бібліотеку winsqlite3, яка входить до складу Windows 10/11
#include <string>
#include <winsqlite/winsqlite3.h>

class Database {
public:
    Database() = default;
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool Open(const std::string& fileName);   // ім'я файлу в UTF-8
    void Close();
    bool Exec(const std::string& sql);         // запит без результату (можна кілька через ;)
    long long LastInsertId() const;

    sqlite3* Handle() const { return db; }
    const std::string& Error() const { return error; }
    void SetError(const std::string& text) { error = text; }

private:
    sqlite3* db = nullptr;
    std::string error;
};

// Підготовлений запит з параметрами ?1, ?2 ...
class Query {
public:
    Query(Database& database, const std::string& sql);
    ~Query();
    Query(const Query&) = delete;
    Query& operator=(const Query&) = delete;

    bool IsValid() const { return stmt != nullptr; }
    void Bind(int index, const std::string& value);
    void Bind(int index, int value);
    bool Next();          // наступний рядок результату SELECT
    bool Execute();       // виконати INSERT, UPDATE або DELETE
    std::string GetText(int column) const;
    int GetInt(int column) const;

private:
    Database& db;
    sqlite3_stmt* stmt = nullptr;
};
