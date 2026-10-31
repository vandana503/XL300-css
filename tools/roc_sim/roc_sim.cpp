// roc_sim - bench tool (not deployable): the operator console (ROC / GCS) of the MAVLink link, over UDP, to exercise css without the real ROC.
// It sends a heartbeat every second (as a ROC does), runs a script of operator actions and prints every frame of the vehicle as a JSON line.
//
//   roc_sim --bind 127.0.0.1:1234 --peer 127.0.0.1:1245 [--key <64 hex>] [--run-s 30] "hb;mode 3;start;wait 3;ftp mission.json file.json;wait 2"
//
// Script actions (separated by ';', executed in order, `wait S` pauses): mode N (0 standby, 1 manual, 2 semi-auto, 3 auto, 4 plc), start, abort,
// action N [p3 p4 p5 p6 p7] (0 hover, 1 float, 2 surface, 3 go to waypoint), shutdown, dropweight, semi yaw depth speed time, interval msgid ms (-1 off),
// request msgid, ftp remote-name local-file, raw cmd p1 p2, wait S.
// Output: one JSON object per line on stdout; {"rx": ...} for a vehicle frame, {"tx": ...} for an action sent.
#include "io/RocPeer.hpp"

#include <arpa/inet.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <netinet/in.h>
#include <nlohmann/json.hpp>
#include <sstream>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

using namespace css;
using json = nlohmann::json;
using Clock = std::chrono::steady_clock;

namespace {

bool endpoint(const std::string &s, sockaddr_in &a)
{
    const size_t c = s.rfind(':');
    if (c == std::string::npos)
        return false;
    a = sockaddr_in{};
    a.sin_family = AF_INET;
    a.sin_port = htons(static_cast<uint16_t>(std::stoi(s.substr(c + 1))));
    return ::inet_pton(AF_INET, s.substr(0, c).c_str(), &a.sin_addr) == 1;
}

std::vector<std::string> split(const std::string &s, char sep)
{
    std::vector<std::string> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, sep))
        out.push_back(item);
    return out;
}

} // namespace

int main(int argc, char **argv)
{
    std::string bind = "127.0.0.1:1234", peer = "127.0.0.1:1245", key, script;
    double runS = 0;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--bind" && i + 1 < argc) bind = argv[++i];
        else if (a == "--peer" && i + 1 < argc) peer = argv[++i];
        else if (a == "--key" && i + 1 < argc) key = argv[++i];
        else if (a == "--run-s" && i + 1 < argc) runS = std::atof(argv[++i]);
        else script = a;
    }
    if (key.empty() && std::getenv("CSS_MAVLINK_KEY"))
        key = std::getenv("CSS_MAVLINK_KEY");
    sockaddr_in me{}, vehicle{};
    if (!endpoint(bind, me) || !endpoint(peer, vehicle))
    {
        std::fprintf(stderr, "usage: roc_sim --bind ip:port --peer ip:port [--key hex] [--run-s S] \"script\"\n");
        return 2;
    }
    const int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    const int reuse = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse);
    if (::bind(fd, reinterpret_cast<sockaddr *>(&me), sizeof me) < 0)
    {
        std::perror("bind");
        return 2;
    }
    ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL, 0) | O_NONBLOCK);

    RocPeer roc(key);
    auto send = [&](const Bytes &b, const char *what) {
        ::sendto(fd, b.data(), b.size(), 0, reinterpret_cast<const sockaddr *>(&vehicle), sizeof vehicle);
        if (what)
            std::cout << json{{"tx", what}}.dump() << "\n" << std::flush;
    };
    std::vector<std::string> steps = split(script, ';');
    size_t next = 0;
    auto start = Clock::now();
    auto nextHb = start;
    auto waitUntil = start;
    while (true)
    {
        const auto now = Clock::now();
        if (now >= nextHb)
        {
            send(roc.heartbeat(), nullptr);
            nextHb = now + std::chrono::seconds(1);
        }
        uint8_t buf[2048];
        for (;;)
        {
            const ssize_t n = ::recv(fd, buf, sizeof buf, 0);
            if (n <= 0)
                break;
            for (const std::string &d : roc.describe(Bytes(buf, buf + n)))
                std::cout << "{\"rx\":" << d << "}\n" << std::flush;
        }
        if (now >= waitUntil && next < steps.size())
        {
            std::stringstream ss(steps[next++]);
            std::string op;
            ss >> op;
            std::vector<double> p;
            std::string tok;
            std::vector<std::string> words;
            while (ss >> tok)
                words.push_back(tok);
            for (const std::string &w : words)
                p.push_back(std::atof(w.c_str()));
            auto param = [&](size_t i) { return static_cast<float>(i < p.size() ? p[i] : 0.0); };
            if (op == "wait")
                waitUntil = now + std::chrono::milliseconds(static_cast<int>(param(0) * 1000));
            else if (op == "mode") send(roc.command(176, param(0)), "mode");
            else if (op == "start") send(roc.command(300, param(0), param(1), param(2)), "start");
            else if (op == "abort") send(roc.command(301, 0, param(0)), "abort");
            else if (op == "action") send(roc.command(50182, 0, param(0), param(1), param(2), param(3), param(4), param(5)), "action");
            else if (op == "shutdown") send(roc.command(50190, 0, param(0)), "shutdown");
            else if (op == "dropweight") send(roc.command(50193, 0, param(0)), "dropweight");
            else if (op == "semi") send(roc.semiAuto(param(0), param(1), param(2), static_cast<uint16_t>(param(3))), "semi");
            else if (op == "interval") send(roc.command(511, param(0), static_cast<float>(p.size() > 1 && p[1] < 0 ? -1.0 : param(1) * 1000.0)), "interval");
            else if (op == "request") send(roc.command(512, param(0)), "request");
            else if (op == "raw") send(roc.command(static_cast<uint16_t>(param(0)), param(1), param(2)), "raw");
            else if (op == "ftp" && words.size() >= 2)
            {
                std::ifstream f(words[1], std::ios::binary);
                std::stringstream content;
                content << f.rdbuf();
                for (const Bytes &fr : roc.uploadFile(words[0], content.str()))
                {
                    send(fr, nullptr);
                    std::this_thread::sleep_for(std::chrono::milliseconds(20));
                }
                std::cout << json{{"tx", "ftp"}, {"bytes", content.str().size()}}.dump() << "\n" << std::flush;
            }
            else if (op != "hb" && !op.empty())
                std::fprintf(stderr, "unknown action: %s\n", op.c_str());
        }
        const double elapsed = std::chrono::duration<double>(Clock::now() - start).count();
        if ((runS > 0 && elapsed >= runS) || (runS <= 0 && next >= steps.size() && Clock::now() >= waitUntil + std::chrono::seconds(2)))
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    ::close(fd);
    return 0;
}
