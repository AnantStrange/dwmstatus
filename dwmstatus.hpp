#pragma once

#include <condition_variable>
#include <mutex>
#include <string>
#include <chrono>
#include <vector>

using namespace std::chrono_literals;
inline constexpr std::string_view DELIM = " | ";
inline constexpr bool STRIP_TRAIL_WSPACE = true;

inline constexpr bool ERROR_NOTIFY = true;
inline constexpr bool ERROR_RETAIN_OUTPUT = false;

inline constexpr std::chrono::seconds TIMEOUT = 10s;
inline constexpr bool TIMEOUT_NOTIFY = true;
inline constexpr bool TIMEOUT_RETAIN_OUTPUT = false;

struct Script{
    std::string cmd;
    std::chrono::seconds interval;
    int signal;
};

struct Task{
    int index;
    Script script;
    std::chrono::steady_clock::time_point next_exec_time;
    bool running;
};

struct SharedState{
    std::vector<std::string> status_arr;
    std::mutex sbuffer_mutex;
    std::condition_variable status_cv;
    uint64_t status_version = 0;
    bool stop_requested = false;
};

enum class ErrorCode : uint8_t {
    NONE  = 0,
    TIMOUT  = 1,
    FORK_FAIL = 2,
    ERR_RET_CODE = 3,
};

enum class NotifType : uint8_t {
    ERROR  = 0,
    TIMEOUT = 1,
};

class Pipe {
    int pipedes[2];
public:
    int out, in;
    Pipe(){
        if(pipe(pipedes) == -1){
            throw std::runtime_error("Pipe could not be created");
        }
        out = pipedes[0];
        in = pipedes[1];
    }
};

