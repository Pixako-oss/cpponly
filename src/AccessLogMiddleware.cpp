#include "cpponly/AccessLogMiddleware.hpp"

#include <chrono>
#include <format>

#include "cpponly/Log.hpp"

namespace only {

Response AccessLogMiddleware::handle(Request& request, const Next& next) {
    Response response = next(request);
    const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - request.startedAt()).count();
    Log::info(std::format("{} \"{} {}\" {} {} {:.2f}ms", request.remoteAddress().empty() ? "-" : request.remoteAddress(), request.method(), request.target(), response.status(), response.body().size(), elapsed));
    return response;
}

}
