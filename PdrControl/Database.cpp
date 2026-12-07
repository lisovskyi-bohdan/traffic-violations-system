// Database.cpp — реалізація класів Database і Query
#include "Database.h"

#pragma comment(lib, "winsqlite3.lib")

Database::~Database()
{
    Close();
}

bool Database::Open(const std::string& fileName)
{
    Close();
    if (sqlite3_open(fileName.c_str(), &db) != SQLITE_OK) {
        error = db ? sqlite3_errmsg(db) : "не вдалося відкрити файл бази даних";
        Close();
        return false;
    }
    // без цього SQLite не перевіряє зовнішні ключі
    return Exec("PRAGMA foreign_keys = ON;");
}

void Database::Close()
{
    if (db) {
        sqlite3_close(db);
        db = nullptr;
    }
}

bool Database::Exec(const std::string& sql)
{
    char* message = nullptr;
    if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &message) != SQLITE_OK) {
        error = message ? message : "помилка виконання запиту";
        sqlite3_free(message);
        return false;
    }
    return true;
}

long long Database::LastInsertId() const
{
    return sqlite3_last_insert_rowid(db);
}

Query::Query(Database& database, const std::string& sql) : db(database)
{
    if (sqlite3_prepare_v2(db.Handle(), sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        db.SetError(sqlite3_errmsg(db.Handle()));
        stmt = nullptr;
    }
}

Query::~Query()
{
    if (stmt)
        sqlite3_finalize(stmt);
}

void Query::Bind(int index, const std::string& value)
{
    if (stmt)
        sqlite3_bind_text(stmt, index, value.c_str(), -1, SQLITE_TRANSIENT);
}

void Query::Bind(int index, int value)
{
    if (stmt)
        sqlite3_bind_int(stmt, index, value);
}

bool Query::Next()
{
    return stmt && sqlite3_step(stmt) == SQLITE_ROW;
}

bool Query::Execute()
{
    if (!stmt)
        return false;
    if (sqlite3_step(stmt) != SQLITE_DONE) {
        db.SetError(sqlite3_errmsg(db.Handle()));
        return false;
    }
    return true;
}

std::string Query::GetText(int column) const
{
    const unsigned char* text = sqlite3_column_text(stmt, column);
    return text ? reinterpret_cast<const char*>(text) : "";
}

int Query::GetInt(int column) const
{
    return sqlite3_column_int(stmt, column);
}
