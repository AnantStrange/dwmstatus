#include <string>
#include "util.hpp"
#include "dwmstatus.hpp"

std::string trim(const std::string& str) {
    size_t start = 0;
    size_t end = str.size();

    while (start < end && std::isspace(static_cast<unsigned char>(str[start]))){
        ++start;
    }

    while (end > start && std::isspace(static_cast<unsigned char>(str[end - 1]))){
        --end;
    }

    return str.substr(start, end - start);
}

static bool dunst_available() {
    static int cached = -1;
    if (cached == -1) {
        cached = (std::system("command -v notify-send >/dev/null 2>&1") == 0);
    }
    return cached;
}

void notify(const Task& task,const NotifType type) {
    if (!dunst_available())
        return;

    std::ostringstream cmd;

    switch (type) {
        case NotifType::ERROR:
            cmd << "notify-send "
                << "\"dwmstatus error\" "
                << "\"Command failed: " << task.script.cmd << "\" "
                << "-u critical";
            break;

        case NotifType::TIMEOUT:
            cmd << "notify-send "
                << "\"dwmstatus timeout\" "
                << "\"Timed out: " << task.script.cmd << "\" "
                << "-u normal";
            break;
    }

    std::system(cmd.str().c_str());
}
