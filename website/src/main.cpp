#include <cpponly/cpponly.hpp>
#include <exception>
#include <filesystem>
#include <memory>

#include "Routes.hpp"

int main(int argc, char** argv) {
    try {
        const std::filesystem::path root = argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::current_path();
        only::App app(only::Config::load(root));
        app.use(std::make_shared<only::SecureHeadersMiddleware>());
        app.use(std::make_shared<only::StaticFilesMiddleware>(app.config().root() / "public"));
        app.use(std::make_shared<only::SessionMiddleware>(std::make_shared<only::MemorySessionStore>(), only::Signer(app.config().require("APP_KEY")), app.config().isProduction()));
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
