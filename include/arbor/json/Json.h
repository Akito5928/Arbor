#pragma once
#include <cstdint>
#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace arbor::json {
class Value {
public:
    using Array = std::vector<Value>;
    using Object = std::map<std::string, Value, std::less<>>;
    using Storage = std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;
    Value() : value_(nullptr) {}
    Value(std::nullptr_t) : value_(nullptr) {}
    Value(bool v) : value_(v) {}
    Value(int v) : value_(static_cast<double>(v)) {}
    Value(std::uint64_t v) : value_(static_cast<double>(v)) {}
    Value(double v) : value_(v) {}
    Value(const char* v) : value_(std::string(v)) {}
    Value(std::string v) : value_(std::move(v)) {}
    Value(Array v) : value_(std::move(v)) {}
    Value(Object v) : value_(std::move(v)) {}
    [[nodiscard]] bool IsNull() const;
    [[nodiscard]] bool IsBool() const;
    [[nodiscard]] bool IsNumber() const;
    [[nodiscard]] bool IsString() const;
    [[nodiscard]] bool IsArray() const;
    [[nodiscard]] bool IsObject() const;
    [[nodiscard]] bool AsBool(bool fallback = false) const;
    [[nodiscard]] double AsNumber(double fallback = 0) const;
    [[nodiscard]] std::string AsString(std::string fallback = {}) const;
    [[nodiscard]] const Array& AsArray() const;
    [[nodiscard]] Array& AsArray();
    [[nodiscard]] const Object& AsObject() const;
    [[nodiscard]] Object& AsObject();
    [[nodiscard]] const Value& Get(std::string_view key) const;
    Value& operator[](std::string key);
    [[nodiscard]] const Storage& Raw() const { return value_; }
private:
    Storage value_;
};
struct ParseResult { Value value; std::string error; std::size_t offset{0}; explicit operator bool() const { return error.empty(); } };
[[nodiscard]] ParseResult Parse(std::string_view input);
[[nodiscard]] std::string Stringify(const Value& value);
[[nodiscard]] std::string Escape(std::string_view input);
}
