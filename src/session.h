#pragma once
#include "bodies.h"
#include "link.h"
#include "scene.h"
#include "simulation.h"
#include "track.h"
#include "weather.h"
#include <memory>

// Playing with friends. There is no server: one of them opens the world in the game, and the others go straight to that
// computer, over the home network or a VPN. So only that computer needs its port open.
//   Who opened it has the map, the zombies, the doors, the lifts and the list of items. It has number 0.
//   Each one has its own body, health and wounds, moves without waiting for anybody, and decides what it hits.
// Thirty times a second each computer tells where its body is, and number 0 passes that on with the zombies. What must
// not get lost (a door, a blow, an item, the map) goes as messages (src/link.h). No Raylib and no window here.
struct Session {
    static constexpr uint16_t usual = 27777; // Port.
    static constexpr int often = 4;          // Steps from one picture to the next.
    static constexpr const char *version = "0.20"; // Only the same one plays together. It stays when nothing of what they tell each other changed.
    std::string says = version;                    // The tests say another one.
    enum State : uint8_t { Off, Hosting, Calling, Playing } state = Off;

    // --- to begin and to end ---
    // Returns an empty text, or why not. Text is the scene that is open, and entry where everybody begins.
    std::string host(Simulation &game, const std::string &text, const std::string &title, const Start &entry, uint16_t port = usual);
    void join(const Address &to);
    void leave();               // Says goodbye.
    void end(Simulation &game); // The same, and the simulation is for one again. What the friends carried stays there.
    bool online() const { return state == Hosting || state == Playing; }
    std::string name = "Survivor", look; // Of the player of this computer, and the character. Before host or join.
    std::string ended;                   // Why it ended, when nobody here asked for it. For the menu.
    // Another map, for everybody. Only who opened the world.
    void changeMap(Simulation &game, const std::string &text, const std::string &title, const Start &entry);
    void kick(int number);
    void wear(const std::string &character); // Another look.

    // --- the map that arrives, in the computer of a friend ---
    bool mapWaits = false; // The text below has to be opened, and then opened() called.
    std::string mapText, mapTitle;
    Start mapEntry;
    void opened(Simulation &game);
    float mapProgress() const; // From 0 to 1, while it comes.
    bool inside() const { return state == Hosting || (state == Playing && serial && !mapWaits); } // The world is open.

    // --- in each frame, and around each step of the simulation ---
    void listen(Simulation &game, double now);
    void before(Simulation &game);
    void after(Simulation &game);
    void flush(double now);

    // --- the friends that are here ---
    struct Person {
        int number;
        std::string name, look;
        float ping = 0;  // Seconds. Zero of oneself and of who opened the world.
        bool ready = true; // Not while the map is still on its way.
    };
    std::vector<Person> people() const;
    static constexpr int most = Guest::most;
    unsigned news = 0; // Changes when somebody comes or goes.
    std::vector<std::string> notes; // What happened, to show for a moment. Whoever shows them takes them out.

    // --- games that are open nearby ---
    struct Found {
        Address at;
        std::string name, map, version;
        int people = 0, most = 0;
        double seen = 0;
        bool same() const { return version == Session::version; }
    };
    std::vector<Found> found;
    void search(bool on); // Asks on every network, again and again.
    Address also;         // Asked too: the last one that was typed.

    const std::vector<Adapter> &networks() const { return cards; } // Of this computer, while hosting or searching.

    Mail *mail = nullptr; // What carries everything. The tests put their own one here. Otherwise it is the socket below.
    Weather *lag = nullptr; // A bad network on purpose, before the socket (--lag).
    Udp socket;
    uint16_t port() const { return socket.port(); }
    size_t sent = 0, received = 0; // Bytes, ever.

  private:
    using Bytes = std::vector<uint8_t>;
    struct Later { // Heard or seen when its moment comes on the screen.
        double at;
        bool heard;
        Noise noise;
        Simulation::Spill spill;
    };
    // What comes from one person, or of the world with it: its clock, its body, and what is still to be heard.
    struct Source {
        Clock pace;
        Track<PersonShot> track;
        std::vector<Later> later;
        uint32_t newest = 0; // Step of the last picture.
        PersonShot last;
        bool any = false;
        std::vector<Noise> noises; // To pass on.
        std::vector<Simulation::Spill> spills;
        void forget() { *this = {}; }
    };
    struct Peer {
        Address at;
        Link link;
        uint32_t token = 0, nonce = 0;
        int number = 0;
        std::string name, look;
        uint8_t serial = 0; // The map it has open.
        bool ready = false, out = false; // Out: who opened the world removed it.
        std::vector<Bytes> pictures; // To send with the next packets.
    };
    std::vector<std::unique_ptr<Peer>> peers; // Of number 0, all of them. Of the others, only number 0.
    Source sources[most];
    std::vector<Track<DeadShot>> dead;
    std::vector<Person> named; // As number 0 tells.
    double clock = 0;          // Of the last listen.
    uint32_t steps = 0;
    uint8_t serial = 0; // Of the map.
    Bytes packed;
    Items first; // As the map begins.
    std::vector<uint32_t> turned; // Doors and curtains that are not as they began.
    std::vector<std::pair<int, int>> lit; // And lamps.
    std::vector<Lifts::Lift> lifts; // As last told.
    double summed = 0, announced = -9, asked = -9, calledAt = 0, heardAt = 0;
    bool searching = false;
    std::vector<Adapter> cards;
    double looked = -99;
    Address goal;
    uint32_t nonce = 0, cookie = 0, secret = 0;
    std::vector<uint32_t> banned;
    unsigned dice = 1;

    Mail &way();
    void post(const Address &to, const Encoder &w);
    uint32_t stamp(const Address &at, uint32_t nonce, int ago) const;
    void letter(Simulation &game, const Address &from, Decoder &in); // A packet that is not of a link.
    void said(Simulation &game, Peer &from, Decoder &in);            // A message.
    void picture(Simulation &game, Peer &from, Decoder &in);
    void welcome(Simulation &game, const Address &from, uint32_t nonce, const std::string &name, const std::string &look);
    void drop(Simulation &game, size_t peer, const std::string &why, uint8_t reason);
    void finish(const std::string &why);
    void tellAll(const Encoder &w);
    void tellPeople();
    void tellMap(Simulation &game, Peer &p);
    void tellState(Simulation &game, Peer &p);
    void tellItems(Simulation &game, Peer &p);
    void tellLift(Simulation &game, size_t k, Peer *only);
    void listed(Simulation &game);
    void begin(Simulation &game, int me);
    void paint(Simulation &game);
    void paintOne(Peer &to, Simulation &game);
    PersonShot shot(const Simulation &game) const;
    void placeGuest(Simulation &game, int n, double moment);
    void placeDead(Simulation &game, double moment);
    void carry(Simulation &game); // The deeds of this computer.
    void order(Simulation &game, Peer &from, Decoder &in);
};
