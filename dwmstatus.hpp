#include <cassert>
#include <condition_variable>
#include <cstdint>
#include <linux/limits.h>
#include <mutex>
#include <stdexcept>
#include <string>
#include <chrono>
#include <sys/types.h>
#include <X11/Xlib.h>
#include <unistd.h>
#include <vector>

using namespace std::chrono_literals;
constexpr std::string DELIM = " | ";
constexpr bool RESPECT_RET_CODE = true;
constexpr bool STRIP_TRAIL_WSPACE = false;
constexpr std::chrono::seconds TIMEOUT = 10s;
constexpr bool TIMEOUT_NOTIFY = false;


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

