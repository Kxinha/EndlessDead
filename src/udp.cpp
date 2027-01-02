#include "udp.h"
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>

#include <iphlpapi.h>
#include <mstcpip.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace {
#ifdef _WIN32
using Size = int;
SOCKET handleOf(intptr_t h) { return SOCKET(h); }
// Windows wants this once before anything else.
bool ready() {
    static const bool ok = [] {
        WSADATA data;
        return WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }();
    return ok;
}
#else
using Size = socklen_t;
int handleOf(intptr_t h) { return int(h); }
bool ready() { return true; }
#endif
sockaddr_in place(const Address &a) {
    sockaddr_in s{};
    s.sin_family = AF_INET;
    s.sin_addr.s_addr = htonl(a.ip);
    s.sin_port = htons(a.port);
    return s;
}
}
std::string Address::text(bool withPort) const {
    char out[32];
    const int n = snprintf(out, sizeof out, "%u.%u.%u.%u", ip >> 24, ip >> 16 & 255, ip >> 8 & 255, ip & 255);
    if (withPort)
        snprintf(out + n, sizeof out - size_t(n), ":%u", port);
    return out;
}
bool Address::parse(const std::string &text, uint16_t port, Address &out) {
    std::string s;
    for (char c : text)
        if (c != ' ')
            s += c;
    if (s.rfind("localhost", 0) == 0)
        s = "127.0.0.1" + s.substr(9);
    unsigned n[4], given = port;
    int used = 0;
    if (s.size() > 21 || sscanf(s.c_str(), "%3u.%3u.%3u.%3u%n", n, n + 1, n + 2, n + 3, &used) != 4)
        return false;
    if (s.size() > size_t(used)) {
        int more = 0;
        if (sscanf(s.c_str() + used, ":%5u%n", &given, &more) != 1 || size_t(used + more) != s.size())
            return false;
    }
    if (n[0] > 255 || n[1] > 255 || n[2] > 255 || n[3] > 255 || !n[0] || !given || given > 65535)
        return false;
    out = {n[0] << 24 | n[1] << 16 | n[2] << 8 | n[3], uint16_t(given)};
    return true;
}
std::string Udp::open(uint16_t port) {
    close();
    if (!ready())
        return "no network";
    const auto made = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
#ifdef _WIN32
    if (made == INVALID_SOCKET)
        return "no network";
    // Otherwise one computer that is not listening makes the next reading fail.
    BOOL off = FALSE;
    DWORD unused = 0;
    WSAIoctl(made, _WSAIOW(IOC_VENDOR, 12), &off, sizeof off, nullptr, 0, &unused, nullptr, nullptr);
    u_long quick = 1;
    ioctlsocket(made, FIONBIO, &quick);
#else
    if (made < 0)
        return "no network";
    fcntl(made, F_SETFL, fcntl(made, F_GETFL, 0) | O_NONBLOCK);
    fcntl(made, F_SETFD, FD_CLOEXEC);
#endif
    handle = intptr_t(made);
    const int on = 1, room = 1 << 20;
    setsockopt(made, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char *>(&on), sizeof on);
    setsockopt(made, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char *>(&room), sizeof room);
    setsockopt(made, SOL_SOCKET, SO_SNDBUF, reinterpret_cast<const char *>(&room), sizeof room);
    sockaddr_in here = place({0, port});
    Size size = sizeof here;
    if (bind(made, reinterpret_cast<sockaddr *>(&here), sizeof here) != 0) {
        close();
        return "port " + std::to_string(port) + " is in use";
    }
    getsockname(made, reinterpret_cast<sockaddr *>(&here), &size);
    mine = ntohs(here.sin_port);
    return {};
}
void Udp::close() {
    if (handle == none)
        return;
#ifdef _WIN32
    closesocket(handleOf(handle));
#else
    ::close(handleOf(handle));
#endif
    handle = none, mine = 0;
}
bool Udp::send(const Address &to, const uint8_t *data, size_t size) {
    if (handle == none)
        return false;
    const sockaddr_in s = place(to);
    return sendto(handleOf(handle), reinterpret_cast<const char *>(data), Size(size), 0, reinterpret_cast<const sockaddr *>(&s), sizeof s) == int(size);
}
int Udp::receive(Address &from, uint8_t *data, size_t room) {
    if (handle == none)
        return -1;
    // One that is too long, or the news that somebody is not listening, does not end the reading of the others.
    for (int tries = 0; tries < 64; tries++) {
        sockaddr_in s{};
        Size size = sizeof s;
        const int n = int(recvfrom(handleOf(handle), reinterpret_cast<char *>(data), Size(room), 0, reinterpret_cast<sockaddr *>(&s), &size));
        if (n >= 0) {
            from = {ntohl(s.sin_addr.s_addr), ntohs(s.sin_port)};
            return n;
        }
#ifdef _WIN32
        if (WSAGetLastError() == WSAEWOULDBLOCK)
            return -1;
#else
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return -1;
#endif
    }
    return -1;
}
std::vector<Adapter> Udp::adapters() {
    std::vector<Adapter> found;
    if (!ready())
        return found;
#ifdef _WIN32
    ULONG size = 32768;
    std::vector<uint64_t> room;
    IP_ADAPTER_ADDRESSES *first = nullptr;
    for (int tries = 0; tries < 4; tries++) {
        room.assign(size / 8 + 1, 0);
        first = reinterpret_cast<IP_ADAPTER_ADDRESSES *>(room.data());
        const ULONG got = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, nullptr, first, &size);
        if (got == NO_ERROR)
            break;
        first = nullptr;
        if (got != ERROR_BUFFER_OVERFLOW)
            break;
    }
    for (auto *a = first; a; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK)
            continue;
        char name[128] = {};
        WideCharToMultiByte(CP_UTF8, 0, a->FriendlyName, -1, name, sizeof name - 1, nullptr, nullptr);
        for (auto *u = a->FirstUnicastAddress; u; u = u->Next) {
            const uint32_t ip = ntohl(reinterpret_cast<sockaddr_in *>(u->Address.lpSockaddr)->sin_addr.s_addr);
            const int bits = std::min<int>(u->OnLinkPrefixLength, 32);
            const uint32_t others = bits >= 31 ? 0 : 0xffffffffu >> bits;
            found.push_back({name, ip, others ? ip | others : 0});
        }
    }
#else
    ifaddrs *all = nullptr;
    if (getifaddrs(&all) != 0)
        return found;
    for (ifaddrs *a = all; a; a = a->ifa_next) {
        if (!a->ifa_addr || a->ifa_addr->sa_family != AF_INET || !(a->ifa_flags & IFF_UP) || a->ifa_flags & IFF_LOOPBACK)
            continue;
        const uint32_t ip = ntohl(reinterpret_cast<sockaddr_in *>(a->ifa_addr)->sin_addr.s_addr);
        const uint32_t mask = a->ifa_netmask ? ntohl(reinterpret_cast<sockaddr_in *>(a->ifa_netmask)->sin_addr.s_addr) : 0xffffffffu;
        found.push_back({a->ifa_name, ip, a->ifa_flags & IFF_BROADCAST && ~mask ? ip | ~mask : 0});
    }
    freeifaddrs(all);
#endif
    return found;
}
std::vector<uint32_t> Udp::neighbours() {
    std::vector<uint32_t> found;
#ifdef __linux__
    if (FILE *f = fopen("/proc/net/arp", "r")) {
        char line[256], text[32];
        unsigned state;
        Address a;
        while (found.size() < 64 && fgets(line, sizeof line, f)) // The first line has the titles.
            if (sscanf(line, "%31s %*s %x", text, &state) == 2 && state & 2 && Address::parse(text, 1, a))
                found.push_back(a.ip);
        fclose(f);
    }
#endif
    return found;
}
