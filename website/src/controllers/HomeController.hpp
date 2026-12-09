#pragma once

#include <cpponly/Request.hpp>
#include <cpponly/Response.hpp>
#include <cpponly/View.hpp>
#include <cpponly/live/Broadcaster.hpp>
#include <memory>

#include "services/ClickCounter.hpp"
#include "services/GuestbookService.hpp"

namespace website {

class HomeController {
public:
    HomeController(const only::View& view, only::live::Broadcaster& live, std::shared_ptr<ClickCounter> counter, std::shared_ptr<GuestbookService> guestbook);

    only::Response index(only::Request& request);
    only::Response greet(only::Request& request);
    only::Response click(only::Request& request);
    only::Response message(only::Request& request);

private:
    static only::Response done(const only::Request& request);

    const only::View& view;
    only::live::Broadcaster& live;
    std::shared_ptr<ClickCounter> counter;
    std::shared_ptr<GuestbookService> guestbook;
};

}
