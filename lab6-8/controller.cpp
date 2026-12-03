#include "ipc.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <poll.h>
#include <set>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
using namespace std;
using namespace chrono_literals;
using Clock = chrono::steady_clock;
extern char **environ;
static volatile sig_atomic_t stopping = 0;

static void stop(int) {
    stopping = 1;
}

struct Node {
    int parent;
    pid_t pid;
};

struct Request {
    int id;
    bool ping;
    vector<int> path;
    Clock::time_point deadline;
    string result;
};

struct System {
    Bus bus;
    string worker;
    map<int, Node> nodes;
    map<string, Request> pending;
    int serial = 0;

    System(string dir, string program) : bus(dir, "control"), worker(move(program)) {
    }

    void terminate(Node &n) {
        if (n.pid <= 0)
            return;
        if (kill(n.pid, SIGKILL) < 0 && errno != ESRCH)
            throw runtime_error(strerror(errno));
        int rc;
        do {
            rc = waitpid(n.pid, nullptr, 0);
        } while (rc < 0 && errno == EINTR);
        if (rc < 0 && errno != ECHILD)
            throw runtime_error(strerror(errno));
        n.pid = 0;
    }

    ~System() {
        for (auto &[id, n] : nodes)
            terminate(n);
    }

    vector<int> route(int id) {
        vector<int> path;
        while (id != -1) {
            path.push_back(id);
            id = nodes.at(id).parent;
        }
        reverse(path.begin(), path.end());
        return path;
    }

    bool alive(const vector<int> &path) {
        for (int id : path) {
            auto &n = nodes.at(id);
            if (n.pid && waitpid(n.pid, nullptr, WNOHANG) == n.pid)
                n.pid = 0;
            if (!n.pid)
                return false;
        }
        return true;
    }

    string endpoint(int id) {
        return to_string(nodes.at(id).pid);
    }

    string receive() {
        auto p = bus.receive();
        if (p[2] == "ready")
            return p[3];
        auto it = pending.find(p[3]);
        if (it == pending.end())
            return "";
        auto &r = it->second;
        if (p[2] == "chunk")
            r.result += p[4];
        else {
            if (r.ping)
                cout << "Ok: 1" << endl;
            else
                cout << "Ok:" << r.id << ": " << r.result << endl;
            pending.erase(it);
        }
        return "";
    }

    void tick() {
        if (bus.ready(0))
            receive();
        for (auto it = pending.begin(); it != pending.end();) {
            auto &r = it->second;
            if (!alive(r.path) || (r.ping && Clock::now() >= r.deadline)) {
                if (r.ping)
                    cout << "Ok: 0" << endl;
                else
                    cout << "Error:" << r.id << ": Node is unavailable" << endl;
                it = pending.erase(it);
            } else
                ++it;
        }
        for (auto &[id, n] : nodes)
            if (n.pid)
                alive({id});
    }

    void create(int id, int parent) {
        if (nodes.count(id))
            throw runtime_error("Already exists");
        if (parent != -1) {
            if (!nodes.count(parent))
                throw runtime_error("Parent not found");
            if (!alive(route(parent)))
                throw runtime_error("Parent is unavailable");
        }
        // The worker derives its unique inbox name from its OS PID.
        string self = to_string(getpid());
        char *args[] = {worker.data(), bus.dir.data(), self.data(), nullptr};
        pid_t pid;
        int rc = posix_spawn(&pid, worker.c_str(), nullptr, nullptr, args, environ);
        if (rc)
            throw runtime_error(strerror(rc));
        Node n{parent, pid};
        auto limit = Clock::now() + 2s;
        while (Clock::now() < limit) {
            if (bus.ready(20) && receive() == to_string(pid)) {
                if (parent != -1)
                    for (auto &[other, child] : nodes)
                        if (child.parent == parent)
                            child.parent = id;
                nodes.emplace(id, n);
                cout << "Ok: " << pid << endl;
                return;
            }
        }
        terminate(n);
        throw runtime_error("Worker startup failed");
    }

    void command(string line, string text = "", string pattern = "") {
        istringstream in(line);
        string op, extra;
        int id, parent = -1;
        if (!(in >> op >> id) || id == -1)
            throw runtime_error("Invalid command");
        in >> ws;
        if (op == "create" && !in.eof() && !(in >> parent))
            throw runtime_error("Invalid parent");
        if (in >> extra)
            throw runtime_error("Invalid command");
        if (op == "create") {
            create(id, parent);
            return;
        }
        if (op != "exec" && op != "remove" && op != "ping")
            throw runtime_error("Invalid command");
        string prefix = op == "exec" ? "Error:" + to_string(id) + ": " : "Error: ";
        if (!nodes.count(id)) {
            cout << prefix << "Not found" << endl;
            return;
        }
        auto path = route(id);
        if (!alive(path)) {
            if (op == "ping")
                cout << "Ok: 0" << endl;
            else
                cout << prefix << "Node is unavailable" << endl;
            return;
        }
        if (op == "remove") {
            for (auto &[key, r] : pending)
                if (find(r.path.begin(), r.path.end(), id) != r.path.end())
                    throw runtime_error("Node is busy");
            terminate(nodes.at(id));
            for (auto &[other, n] : nodes)
                if (n.parent == id)
                    n.parent = nodes.at(id).parent;
            nodes.erase(id);
            cout << "Ok" << endl;
            return;
        }
        if (op == "exec") {
            auto valid = [](const string &s) {
                return s.size() <= 100000000 &&
                       s.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopq"
                                           "rstuvwxyz0123456789") == string::npos;
            };
            if (!valid(text) || !valid(pattern) || pattern.empty()) {
                cout << prefix << "Invalid input" << endl;
                return;
            }
        }
        string out, back = "control";
        for (int step : path) {
            if (!out.empty())
                out += ' ';
            out += endpoint(step);
            if (step != id)
                back = endpoint(step) + " " + back;
        }
        string key = to_string(++serial);
        Packet p{out, back, op, key, move(text), move(pattern)};
        forward(bus, p);
        pending.emplace(key, Request{id, op == "ping", move(path), Clock::now() + 1s, {}});
    }
};

int main(int, char **argv) try {
    char dir[] = "/tmp/lab678-XXXXXX";
    if (!mkdtemp(dir))
        throw runtime_error(strerror(errno));

    struct Cleanup {
        string dir;

        ~Cleanup() {
            error_code ec;
            filesystem::remove_all(dir, ec);
        }
    } cleanup{dir};

    System system(dir, (filesystem::absolute(argv[0]).parent_path() / "worker").string());
    signal(SIGINT, stop);
    signal(SIGTERM, stop);
    string buffer, line, command, text;
    int stage = 0;
    bool eof = false;
    while (!stopping && (!eof || !system.pending.empty())) {
        system.tick();
        pollfd input{STDIN_FILENO, POLLIN, 0};
        if (eof) {
            system.bus.ready(5);
            continue;
        }
        int rc = poll(&input, 1, 5);
        if (rc < 0 && errno == EINTR)
            continue;
        check(rc);
        if (!rc)
            continue;
        char data[65536];
        auto count = read(0, data, sizeof data);
        if (count < 0 && errno == EINTR)
            continue;
        check(count);
        size_t scanned = buffer.size();
        if (count)
            buffer.append(data, count);
        else {
            eof = true;
            if (!buffer.empty())
                buffer += '\n';
        }
        size_t start = 0, end;
        while ((end = buffer.find('\n', scanned)) != string::npos) {
            line = buffer.substr(start, end - start);
            start = end + 1;
            scanned = start;
            try {
                if (stage == 1) {
                    text = move(line);
                    stage = 2;
                } else if (stage == 2) {
                    stage = 0;
                    system.command(command, move(text), move(line));
                } else {
                    string op;
                    istringstream(line) >> op;
                    if (op == "exec") {
                        command = line;
                        stage = 1;
                    } else if (!op.empty())
                        system.command(line);
                }
            } catch (const exception &e) {
                cout << "Error: " << e.what() << endl;
            }
        }
        buffer.erase(0, start);
        if (eof && stage)
            cout << "Error: Incomplete exec" << endl;
    }
} catch (const exception &e) {

    cerr << e.what() << endl;
    return 1;
}
