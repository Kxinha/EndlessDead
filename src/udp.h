#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Datagrams between computers, IPv4 only: what every VPN and every home network has. No Raylib here.
struct Address {
    uint32_t ip = 0; // The first number of the four in the highest byte.
    uint16_t port = 0;
    bool operator==(const Address &o) const { return ip == o.ip && port == o.port; }
    bool operator!=(const Address &o) const { return !(*this == o); }
    std::string text(bool withPort = true) const;
    // "192.168.0.7" or "192.168.0.7:27777". Without a port it takes the one given.
    static bool parse(const std::string &text, uint16_t port, Address &out);
};
// A network card, or what a VPN makes to look like one.
struct Adapter {
    std::string name;
    uint32_t ip = 0, all = 0; // All: reaches every computer of that network at once.
};
// Who carries the datagrams: the network, or a test that loses and delays some (src/weather.h).
struct Mail {
    virtual ~Mail() = default;
    virtual bool send(const Address &to, const uint8_t *data, size_t size) = 0;
    // The size of the next one that waits, or -1. Never blocks.
    virtual int receive(Address &from, uint8_t *data, size_t room) = 0;
};
struct Udp : Mail {
    Udp() = default;
    Udp(const Udp &) = delete;
    Udp &operator=(const Udp &) = delete;
    ~Udp() override { close(); }
    // Port zero takes any free one. Returns an empty text, or why it could not.
    std::string open(uint16_t port);
    void close();
    bool isOpen() const { return handle != none; }
    uint16_t port() const { return mine; }
    bool send(const Address &to, const uint8_t *data, size_t size) override;
    int receive(Address &from, uint8_t *data, size_t room) override;
    static std::vector<Adapter> adapters();
    // Addresses that this computer already knows on its networks. Linux only: a firewall there drops the answers to a
    // question made to everybody, and lets in the answer to one made to a single address.
    static std::vector<uint32_t> neighbours();

  private:
    static constexpr intptr_t none = -1;
    intptr_t handle = none;
    uint16_t mine = 0;
};
