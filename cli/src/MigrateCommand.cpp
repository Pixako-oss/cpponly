#include <algorithm>
#include <cpponly/Config.hpp>
#include <cpponly/db/Database.hpp>
#include <cpponly/db/Query.hpp>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "cpponly/cli/Commands.hpp"
#include "cpponly/cli/Project.hpp"

namespace only::cli {

std::string MigrateCommand::name() const {
    return "migrate";
}

std::string MigrateCommand::usage() const {
    return "migrate                  Run new database/migrations/*.sql files in name order";
}

int MigrateCommand::run(const std::vector<std::string>&, std::ostream& out) {
    const auto project = Project::find(std::filesystem::current_path());
    if (!project) {
        throw std::runtime_error("no cpponly project found here or in a parent directory");
    }
    const auto folder = project->root() / "database" / "migrations";
    std::vector<std::filesystem::path> files;
    if (std::filesystem::is_directory(folder)) {
        for (const auto& entry : std::filesystem::directory_iterator(folder)) {
            if (entry.is_regular_file() && entry.path().extension() == ".sql") {
                files.push_back(entry.path());
            }
        }
    }
    std::sort(files.begin(), files.end());
    auto database = db::Database::mysql(Config::load(project->root()));
    database->run("CREATE TABLE IF NOT EXISTS `cpponly_migrations` (`name` VARCHAR(255) NOT NULL PRIMARY KEY, `ran_at` DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP)");
    int ran = 0;
    for (const auto& file : files) {
        const auto name = file.filename().string();
        if (db::Query("cpponly_migrations").where("name", name).count(*database) > 0) {
            continue;
        }
        std::ifstream input(file, std::ios::binary);
        std::ostringstream buffer;
        buffer << input.rdbuf();
        for (const auto& statement : statements(buffer.str())) {
            database->run(statement);
        }
        db::Query("cpponly_migrations").insert(*database, {{"name", name}});
        out << "Migrated " << name << "\n";
        ++ran;
    }
    out << (ran == 0 ? "Nothing to migrate\n" : "Done\n");
    return 0;
}

std::vector<std::string> MigrateCommand::statements(const std::string& sql) {
    std::vector<std::string> result;
    std::string current;
    char quote = 0;
    for (std::size_t i = 0; i < sql.size(); ++i) {
        const char c = sql[i];
        if (quote == 0 && c == '-' && i + 1 < sql.size() && sql[i + 1] == '-') {
            const auto end = sql.find('\n', i);
            i = end == std::string::npos ? sql.size() : end;
            current.push_back('\n');
            continue;
        }
        if (quote != 0) {
            current.push_back(c);
            if (c == '\\' && i + 1 < sql.size()) {
                current.push_back(sql[++i]);
            } else if (c == quote) {
                quote = 0;
            }
            continue;
        }
        if (c == '\'' || c == '"' || c == '`') {
            quote = c;
        }
        if (c == ';') {
            if (current.find_first_not_of(" \t\r\n") != std::string::npos) {
                result.push_back(current.substr(current.find_first_not_of(" \t\r\n")));
            }
            current.clear();
            continue;
        }
        current.push_back(c);
    }
    if (current.find_first_not_of(" \t\r\n") != std::string::npos) {
        result.push_back(current.substr(current.find_first_not_of(" \t\r\n")));
    }
    return result;
}

}
