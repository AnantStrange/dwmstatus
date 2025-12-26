#include "dwmstatus.hpp"
#include "util.hpp"
#include <thread>
#include <iostream>
#include <X11/Xlib.h>
#include <sys/wait.h>

using steady_clock = std::chrono::steady_clock;

int setStatus(SharedState &shared_state) {
    std::cout<<"setStatus Running\n";
    std::vector<std::string> l_status_arr;
    std::unique_lock<std::mutex> sbuf_lock(shared_state.sbuffer_mutex);
    std::string status_str;
    uint64_t seen_version = 0;

    Display *dpy = XOpenDisplay(nullptr);
    if (!dpy) {
        return 0;
    }
    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);

    while(!shared_state.stop_requested){
        shared_state.status_cv.wait(sbuf_lock, [&shared_state,&seen_version] {
                return shared_state.stop_requested || shared_state.status_version != seen_version;
                });
        l_status_arr = shared_state.status_arr;
        seen_version = shared_state.status_version;
        sbuf_lock.unlock();
        status_str.clear();

        for (size_t i = 0; i < l_status_arr.size(); ++i) {
            if (i != 0){
                status_str += DELIM;
            }
            status_str += l_status_arr[i];
        }
        std::cout<<"Setting Status : "<<status_str<<"\n";

        XStoreName(dpy, root, status_str.c_str());
        XFlush(dpy);
        sbuf_lock.lock();
    }
    XCloseDisplay(dpy);
    return 0;
}

std::pair<std::string, ErrorCode> getOutput(const Task &task){
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);

    Script script = task.script;
    std::string output = "";
    std::cout << "Running Task : " << script.cmd << " at " << std::ctime(&t);
    Pipe pipe;

    pid_t pid = fork();
    if(pid == -1){
        return {"",ErrorCode::FORK_FAIL};
    }
    else if(pid == 0){
        // child
        close(pipe.out);
        dup2(pipe.in, STDOUT_FILENO);
        dup2(pipe.in, STDERR_FILENO);
        execlp(script.cmd.c_str(), script.cmd.c_str(), (char*)NULL);
        _exit(127);
    }
    // parent
    close(pipe.in);
    char buf[4096];
    auto start = steady_clock::now();
    int ret_val = 0;
    bool force_killed = false;
    ssize_t bytes_read;
    ErrorCode err = ErrorCode::NONE;
    while (true) {
        // non-blocking wait
        pid_t r = waitpid(pid, &ret_val, WNOHANG);
        if (r == pid){
            break;  // child exited
        }

        if (TIMEOUT != 0s && steady_clock::now() - start > TIMEOUT) {
            kill(pid, SIGKILL);          // force kill
            waitpid(pid, &ret_val, 0);    // reap
            force_killed = true;
            break;
        }

        // read whatever is available
        while ((bytes_read = read(pipe.out, buf, sizeof(buf))) > 0){
            output.append(buf, bytes_read);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    // drain remaining output
    while ((bytes_read = read(pipe.out, buf, sizeof(buf))) > 0){
        output.append(buf, bytes_read);
    }
    close(pipe.out);

    if(ret_val != 0){
        err = ErrorCode::ERR_RET_CODE;
        if(ERROR_NOTIFY){
            notify(task, NotifType::ERROR);
        }
        if(!ERROR_RETAIN_OUTPUT){
            err = ErrorCode::ERR_RET_CODE;
            output = "Ret : " + std::to_string(ret_val);
        }
    }
    if(force_killed){
        err = ErrorCode::TIMOUT;
        if(TIMEOUT_NOTIFY){
            notify(task, NotifType::TIMEOUT);
        }
        if(!TIMEOUT_RETAIN_OUTPUT){
            output = task.script.cmd + " : TIMEOUT";
        }
    }

    if (STRIP_TRAIL_WSPACE) {
        output = trim(output);
    }

    // std::cout<<"Task : "<<task.script.cmd<<" ret_val : "<<ret_val<<" output : "<<output;
    return {output,err};
}


void updateStatusBuffer(Task &task, SharedState &shared_state) {
    task.running = true;
    std::string output; ErrorCode err;
    std::tie(output, err) = getOutput(task);
    switch (err) {
        case ErrorCode::TIMOUT:
            std::cout<<"Timed out for Task "<<task.script.cmd<<"\n";
            if(TIMEOUT_RETAIN_OUTPUT){
                std::cout <<". Retaining prev output for Task :" << task.script.cmd<<"\n";
                return;
            }
            break;
        case ErrorCode::ERR_RET_CODE:
            std::cout<<"Received return code for Task "<<task.script.cmd<<"\n";
            if(ERROR_RETAIN_OUTPUT){
                std::cout <<". Retaining prev output for Task :" << task.script.cmd<<"\n";
                return;
            }
            break;
        case ErrorCode::FORK_FAIL:
            return;
        default:
            break;
    }
    std::cout<<"Got output for Task "<<task.script.cmd<<" : "<<output;
    {
        std::lock_guard<std::mutex> lk(shared_state.sbuffer_mutex);
        shared_state.status_arr[task.index] = output;
    }
    shared_state.status_version++;
    shared_state.status_cv.notify_all();
    task.running = false;
}

int main() {
    using namespace std::chrono_literals;
    static constexpr Script scripts[] = {
        // cmd, interval, signal
        {"cpu.sh",		5s,	15},
        {"nettraf.sh",	2s,	17},  
        {"disks.sh",  	300s,    18},
        {"memory.sh",	10s,	19},
        {"load.sh",		120s,	20},
        {"volume.sh",	30s,	21},
        {"battery.sh",	90s,	22},
        {"clock.sh",     120s, 23},
        {"wifistatus.sh",60s, 24},
    };

    constexpr int N_SCRIPTS = sizeof(scripts) / sizeof(Script);

    SharedState shared_state;
    shared_state.status_arr.resize(N_SCRIPTS);

    Task tasks[N_SCRIPTS];
    for (int i = 0; i < N_SCRIPTS; i++) {
        tasks[i].script = scripts[i];
        tasks[i].next_exec_time = steady_clock::now();
        tasks[i].index = i;
        tasks[i].running = false;
    }

    std::thread setStatusThread(setStatus, std::ref(shared_state));
    while (1) {
        steady_clock::time_point next_wakeup = tasks[0].next_exec_time;
        steady_clock::time_point curr_time = steady_clock::now();

        for (Task &task : tasks) {
            if (task.next_exec_time <= curr_time) {
                if (task.running) {
                    // std::cout<<"Task Skipping as was running :"<<task.script.cmd<<"\n";
                    continue;
                }
                std::thread updateStatusBufferThread(updateStatusBuffer, std::ref(task), std::ref(shared_state));
                updateStatusBufferThread.detach();
                task.next_exec_time = curr_time + task.script.interval;
            }
            if (task.next_exec_time < next_wakeup) {
                next_wakeup = task.next_exec_time;
            }
        }

        std::this_thread::sleep_until(next_wakeup);
    }

    {
        std::lock_guard<std::mutex> lk(shared_state.sbuffer_mutex);
        shared_state.stop_requested = true;
    }
    shared_state.status_cv.notify_all();

    return 0;
}
