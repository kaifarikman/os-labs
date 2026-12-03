#include "ipc.hpp"
#include <deque>
#include <future>
#include <filesystem>
#include <iostream>
using namespace std;
using namespace std::chrono_literals;

// KMP keeps the longest matching prefix, including after a complete match.
void search(const string &text, const string &pattern, auto emit) {
    vector<int> prefix(pattern.size());
    for (size_t i = 1, j = 0; i < pattern.size(); ++i) {
        while (j && pattern[i] != pattern[j])
            j = prefix[j - 1];
        if (pattern[i] == pattern[j])
            ++j;
        prefix[i] = j;
    }
    string chunk;
    bool found = false;
    for (size_t i = 0, j = 0; i < text.size(); ++i) {
        while (j && text[i] != pattern[j])
            j = prefix[j - 1];
        if (text[i] == pattern[j])
            ++j;
        if (j == pattern.size()) {
            if (found)
                chunk += ';';
            found = true;
            chunk += to_string(i + 1 - j);
            if (chunk.size() >= 65536) {
                emit(move(chunk));
                chunk.clear();
            }
            j = prefix[j - 1];
        }
    }
    emit(found ? move(chunk) : "-1");
}

int main(int argc, char **argv) try {
    if (argc != 3)
        return 2;
    // The controller passes its PID: if it dies (even by SIGKILL) this worker
    // is re-parented, notices it, removes the socket directory and exits.
    const pid_t controller = static_cast<pid_t>(stol(argv[2]));
    string name = to_string(getpid());
    Bus bus(argv[1], name);
    bus.send("control", {"", "", "ready", name});
    deque<Packet> jobs, replies;
    mutex lock;
    future<void> task;
    for (;;) {
        if (getppid() != controller) {
            error_code ec;
            filesystem::remove_all(argv[1], ec);
            _exit(0);
        }
        if (bus.ready(5)) {
            auto p = bus.receive();
            if (!p[0].empty())
                forward(bus, p);
            else if (p[2] == "exec")
                jobs.push_back(move(p));
            else {
                p[0] = p[1];
                p[2] = "pong";
                forward(bus, p);
            }
        }
        if (task.valid() && task.wait_for(0ms) == future_status::ready)
            task.get();
        if (!task.valid() && !jobs.empty()) {
            auto job = move(jobs.front());
            jobs.pop_front();
            task = async(launch::async, [&, p = move(job)] {
                search(p[4], p[5], [&](string chunk) {
                    lock_guard guard(lock);
                    replies.push_back({p[1], "", "chunk", p[3], move(chunk)});
                });
                lock_guard guard(lock);
                replies.push_back({p[1], "", "done", p[3]});
            });
        }
        deque<Packet> out;
        {
            lock_guard guard(lock);
            out.swap(replies);
        }
        for (auto &p : out)
            forward(bus, p);
    }
} catch (const exception &e) {

    cerr << e.what() << endl;
    return 1;
}
