#include <cpponly/cpponly.hpp>
#include <chrono>
#include <exception>
#include <filesystem>
#include <memory>

#include "Routes.hpp"

namespace {

std::shared_ptr<only::SessionStore> sessionStore(const only::Config& config) {
    const auto lifetime = std::chrono::minutes(config.getInt("SESSION_LIFETIME", 120));
    if (config.get("SESSION_DRIVER") == "database" && !config.get("DB_DATABASE").empty()) {
        auto store = std::make_shared<only::db::MySqlSessionStore>(only::db::Database::mysql(config), lifetime);
        store->createTable();
        return store;
    }
    return std::make_shared<only::MemorySessionStore>(lifetime);
}

}

int main(int argc, char** argv) {
    try {
        const std::filesystem::path root = argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::current_path();
        only::App app(only::Config::load(root));
        if (app.config().getBool("ACCESS_LOG", true)) {
            app.use(std::make_shared<only::AccessLogMiddleware>());
        }
        auto headers = std::make_shared<only::SecureHeadersMiddleware>();
        if (app.config().isProduction() && app.config().getBool("HSTS", true)) {
            headers->strictTransport(std::chrono::days(365));
        }
        app.use(headers);
        app.use(std::make_shared<only::StaticFilesMiddleware>(app.config().root() / "public"));
        app.use(std::make_shared<only::SessionMiddleware>(sessionStore(app.config()), only::Signer(app.config().require("APP_KEY")), app.config().isProduction()));
        app.use(std::make_shared<only::CsrfMiddleware>());
        app.enableLive();
        website::registerServices(app);
        website::registerRoutes(app);
        app.listen();
        return 0;
    } catch (const std::exception& error) {
        only::Log::error(error.what());
        return 1;
    }
}
