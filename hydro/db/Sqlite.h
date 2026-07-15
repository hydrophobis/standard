#pragma once

#include <sqlite3.h>
#include <string>
#include <vector>
#include <stdexcept>
#include <memory>

namespace db
{

class SqliteException : public std::runtime_error
{
public:
    explicit SqliteException(const std::string& message)
        : std::runtime_error(message)
    {
    }
};

class SqliteStatement
{
public:
    explicit SqliteStatement(sqlite3_stmt* stmt)
        : stmt_(stmt)
    {
    }

    ~SqliteStatement()
    {
        if (stmt_)
        {
            sqlite3_finalize(stmt_);
        }
    }

    SqliteStatement(const SqliteStatement&) = delete;
    SqliteStatement& operator=(const SqliteStatement&) = delete;

    SqliteStatement(SqliteStatement&& other) noexcept
        : stmt_(other.stmt_)
    {
        other.stmt_ = nullptr;
    }

    SqliteStatement& operator=(SqliteStatement&& other) noexcept
    {
        if (this != &other)
        {
            if (stmt_)
            {
                sqlite3_finalize(stmt_);
            }
            stmt_ = other.stmt_;
            other.stmt_ = nullptr;
        }
        return *this;
    }

    void Bind(int index, int value)
    {
        if (sqlite3_bind_int(stmt_, index, value) != SQLITE_OK)
        {
            throw SqliteException("Failed to bind int");
        }
    }

    void Bind(int index, int64_t value)
    {
        if (sqlite3_bind_int64(stmt_, index, value) != SQLITE_OK)
        {
            throw SqliteException("Failed to bind int64");
        }
    }

    void Bind(int index, double value)
    {
        if (sqlite3_bind_double(stmt_, index, value) != SQLITE_OK)
        {
            throw SqliteException("Failed to bind double");
        }
    }

    void Bind(int index, const std::string& value)
    {
        if (sqlite3_bind_text(stmt_, index, value.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK)
        {
            throw SqliteException("Failed to bind text");
        }
    }

    void BindNull(int index)
    {
        if (sqlite3_bind_null(stmt_, index) != SQLITE_OK)
        {
            throw SqliteException("Failed to bind null");
        }
    }

    bool Step()
    {
        int rc = sqlite3_step(stmt_);
        if (rc == SQLITE_ROW)
        {
            return true;
        }
        if (rc == SQLITE_DONE)
        {
            return false;
        }
        throw SqliteException(sqlite3_errstr(rc));
    }

    int ColumnInt(int col) const
    {
        return sqlite3_column_int(stmt_, col);
    }

    int64_t ColumnInt64(int col) const
    {
        return sqlite3_column_int64(stmt_, col);
    }

    double ColumnDouble(int col) const
    {
        return sqlite3_column_double(stmt_, col);
    }

    std::string ColumnText(int col) const
    {
        const unsigned char* text = sqlite3_column_text(stmt_, col);
        return text ? reinterpret_cast<const char*>(text) : "";
    }

    int ColumnCount() const
    {
        return sqlite3_column_count(stmt_);
    }

    void Reset()
    {
        if (sqlite3_reset(stmt_) != SQLITE_OK)
        {
            throw SqliteException("Failed to reset statement");
        }
    }

    void ClearBindings()
    {
        if (sqlite3_clear_bindings(stmt_) != SQLITE_OK)
        {
            throw SqliteException("Failed to clear bindings");
        }
    }

private:
    sqlite3_stmt* stmt_;
};

class SqliteDb
{
public:
    explicit SqliteDb(const std::string& dbPath)
        : db_(nullptr)
    {
        if (sqlite3_open(dbPath.c_str(), &db_) != SQLITE_OK)
        {
            std::string err = sqlite3_errmsg(db_);
            sqlite3_close(db_);
            db_ = nullptr;
            throw SqliteException("Failed to open database: " + err);
        }
    }

    ~SqliteDb()
    {
        if (db_)
        {
            sqlite3_close(db_);
        }
    }

    SqliteDb(const SqliteDb&) = delete;
    SqliteDb& operator=(const SqliteDb&) = delete;

    SqliteDb(SqliteDb&& other) noexcept
        : db_(other.db_)
    {
        other.db_ = nullptr;
    }

    SqliteDb& operator=(SqliteDb&& other) noexcept
    {
        if (this != &other)
        {
            if (db_)
            {
                sqlite3_close(db_);
            }
            db_ = other.db_;
            other.db_ = nullptr;
        }
        return *this;
    }

    void Execute(const std::string& sql)
    {
        char* errMsg = nullptr;
        if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK)
        {
            std::string err = errMsg;
            sqlite3_free(errMsg);
            throw SqliteException("Execute error: " + err);
        }
    }

    SqliteStatement Prepare(const std::string& sql)
    {
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
        {
            throw SqliteException(sqlite3_errmsg(db_));
        }
        return SqliteStatement(stmt);
    }

    int64_t LastInsertRowId() const
    {
        return sqlite3_last_insert_rowid(db_);
    }

    int Changes() const
    {
        return sqlite3_changes(db_);
    }

private:
    sqlite3* db_;
};

} // namespace db
