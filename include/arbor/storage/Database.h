#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <cstddef>
#include <variant>
#include <vector>
struct sqlite3; struct sqlite3_stmt;
namespace arbor::storage {
using SqlValue = std::variant<std::nullptr_t, std::int64_t, double, std::string>;
class Statement final {
public:
    Statement() = default; explicit Statement(sqlite3_stmt* stmt); ~Statement();
    Statement(Statement&& other) noexcept; Statement& operator=(Statement&& other) noexcept;
    Statement(const Statement&) = delete; Statement& operator=(const Statement&) = delete;
    bool Bind(int index, const SqlValue& value); bool Bind(int index, std::string value);
    bool Step(); void Reset();
    [[nodiscard]] bool IsRow() const; [[nodiscard]] bool IsDone() const;
    [[nodiscard]] std::int64_t Int64(int column) const; [[nodiscard]] double Double(int column) const;
    [[nodiscard]] std::string Text(int column) const; [[nodiscard]] bool IsNull(int column) const;
private: sqlite3_stmt* stmt_{nullptr}; int lastResult_{0};
};
class Database final {
public:
    Database() = default; ~Database(); Database(const Database&) = delete; Database& operator=(const Database&) = delete;
    bool Open(const std::filesystem::path& path); void Close();
    [[nodiscard]] bool IsOpen() const noexcept;
    bool Execute(std::string_view sql); [[nodiscard]] Statement Prepare(std::string_view sql);
    bool Begin(); bool Commit(); bool Rollback();
    [[nodiscard]] std::int64_t LastInsertId() const; [[nodiscard]] int Changes() const;
    [[nodiscard]] std::string LastError() const;
private: sqlite3* db_{nullptr}; std::string lastError_;
};
bool InitializeSchema(Database& db);
}
