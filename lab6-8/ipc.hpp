#pragma once
#include <cerrno>
#include <cstring>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>
#include <zmq.h>
using std::string;
using Packet = std::vector<string>;

inline void check(int rc) {
    if (rc < 0)
        throw std::runtime_error(zmq_strerror(errno));
}

// Each process owns one inbox. Multipart messages preserve frame boundaries.
struct Bus {
    string dir;
    void *ctx, *in;
    std::map<string, void *> outputs;

    Bus(string directory, string name) : dir(directory), ctx(zmq_ctx_new()) {
        if (!ctx)
            throw std::runtime_error("zmq_ctx_new");
        in = socket(ZMQ_PULL);
        check(zmq_bind(in, address(name).c_str()));
    }

    string address(const string &name) {
        return "ipc://" + dir + "/" + name;
    }

    void *socket(int type) {
        void *s = zmq_socket(ctx, type);
        if (!s)
            throw std::runtime_error("zmq_socket");
        int zero = 0, timeout = 1000;
        check(zmq_setsockopt(s, ZMQ_LINGER, &zero, sizeof zero));
        check(zmq_setsockopt(s, ZMQ_SNDTIMEO, &timeout, sizeof timeout));
        return s;
    }

    void send(const string &dest, const Packet &p) {
        auto &s = outputs[dest];
        if (!s) {
            s = socket(ZMQ_PUSH);
            check(zmq_connect(s, address(dest).c_str()));
        }
        for (size_t i = 0; i < p.size(); ++i)
            check(zmq_send(s, p[i].data(), p[i].size(), i + 1 < p.size() ? ZMQ_SNDMORE : 0));
    }

    Packet receive() {
        Packet p;
        int more;
        do {
            zmq_msg_t m;
            check(zmq_msg_init(&m));
            check(zmq_msg_recv(&m, in, 0));
            p.emplace_back(static_cast<char *>(zmq_msg_data(&m)), zmq_msg_size(&m));
            more = zmq_msg_more(&m);
            check(zmq_msg_close(&m));
        } while (more);
        return p;
    }

    bool ready(int ms) {
        zmq_pollitem_t item{in, 0, ZMQ_POLLIN, 0};
        int rc = zmq_poll(&item, 1, ms);
        if (rc < 0 && errno == EINTR)
            return false;
        check(rc);
        return rc > 0;
    }

    ~Bus() {
        for (auto entry : outputs)
            zmq_close(entry.second);
        zmq_close(in);
        zmq_ctx_term(ctx);
    }
};

// Frame 0 contains the remaining route, as space-separated endpoint names.
inline void forward(Bus &bus, Packet &p) {
    auto split = p[0].find(' ');
    string next = p[0].substr(0, split);
    p[0] = split == string::npos ? "" : p[0].substr(split + 1);
    bus.send(next, p);
}
