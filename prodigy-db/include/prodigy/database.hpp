#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include <optional>

namespace prodigy {
struct Column {
    std::string name, type;
    bool notNull=false, primaryKey=false, unique=false;
    std::optional<std::string> defaultValue;
};
using Row = std::vector<std::string>;

class Database {
public:
    explicit Database(std::filesystem::path root = "data");
    std::string execute(const std::string& sql);
    std::string currentDatabase() const { return currentDb_; }
private:
    std::filesystem::path root_;
    std::string currentDb_;
    std::filesystem::path dbPath() const;
    std::filesystem::path tablePath(const std::string&) const;
    std::vector<Column> loadSchema(const std::string&) const;
    std::vector<Row> loadRows(const std::string&, const std::vector<Column>&) const;
    void saveTable(const std::string&, const std::vector<Column>&, const std::vector<Row>&) const;
};
}
