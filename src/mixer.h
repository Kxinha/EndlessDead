#pragma once
#include "jobs.h"
#include "sounds.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <string>

struct stb_vorbis;

// The places with an ambience of their own, and the music: long recordings, played straight from the compressed file.
namespace bed {
enum Id : uint8_t { House, Upstairs, Cellar, Apartment, Office, Corridor, Hall, Garage, Machinery, Night, ForestWind,
                    HighWind, Rain, Music, Count, None = Count };
constexpr const char *names[Count] = {"house", "upstairs", "cellar", "apartment", "office", "corridor", "hall", "garage",
                                      "machinery", "night", "forest_wind", "high_wind", "rain", "music"};
}
// How something is heard now.
struct Hearing {
    float gain = 1, pan = 0; // Pan from -1, left, to 1, right.
    float cutoff = 20000;    // In Hz: a wall in between takes the treble.
    float pitch = 1;
    float echo = 1;          // How much of it the room answers, against the gain above.
};
// How a place answers to the sounds inside it. An echo repeats the recordings, it is no sound of its own.
struct Space {
    float seconds = 0; // Until it dies: 60 dB down.
    float wet = 0;     // Zero: outdoors.
    float size = 1;    // Of the longest way between two walls, in metres.
    float treble = 1;  // From 0, all swallowed by carpets and beds, to 1.
};
// Adds recordings together. It never makes a sound of its own. No Raylib and no sound card: src/listener.cpp gives it one,
// and the tests listen to what render writes. Everything but render is for the main thread.
class SoundMixer {
  public:
    static constexpr int rate = 44100, voices = 40;
    ~SoundMixer();
    // Reads sounds.txt and starts the background jobs that read the recordings. What is missing stays silent.
    std::string open(const std::string &folder);
    bool ready() const;  // Every short sound is in memory.
    void wait();         // Until then.
    int takes(sound::Id id) const { return int(clips[id].size()); }
    float seconds(sound::Id id, int take) const;
    size_t bytes() const; // Of recordings in memory.

    // Starts a recording. A looped one plays until stop. Of the interface: also while the game is paused. Returns its
    // number, or zero when there is nothing to play yet.
    int play(sound::Id id, int take, const Hearing &h, bool interface = false, bool loop = false, float from = 0);
    void change(int voice, const Hearing &h);
    void stop(int voice, float seconds = .15f);
    void silence();       // Every voice of the game, for another map.
    // Volume an ambience goes to, in about so many seconds. Zero stops it, and it goes on from there later.
    void ambience(bed::Id id, float gain, float cutoff, float seconds);
    // The next sounds are made in another place. What still rings in the last one goes on ringing there.
    void space(const Space &s);
    void running(bool on) { playing = on; } // The game: paused, its voices freeze.
    void master(float gain) { loud = gain; }
    int busy() const;     // Voices in use.

    void render(float *out, int frames); // Stereo. For the thread of the sound card.

  private:
    struct Bank {
        std::vector<int16_t> samples;
        float rate = 1; // Of the samples, against rate above.
        std::atomic<bool> ready{false};
    };
    struct Clip {
        const Bank *bank;
        int first, length;
    };
    struct Voice {
        const Clip *clip = nullptr;
        int number = 0;
        double at = 0;
        float pitch = 1, left = 0, right = 0, toLeft = 0, toRight = 0;
        float filter = 1, low[2] = {};
        float fade = 1, fading = 0; // Per second, once it was told to stop.
        bool interface = false, loop = false;
        float echo = 1;
    };
    // Eight delays that feed each other, with lengths that share no divisor: the usual way of making a room.
    struct Echo {
        static constexpr int lines = 8, most = 4096;
        std::vector<float> ring;
        int length[lines] = {}, at[lines] = {};
        float keep[lines] = {}, low[lines] = {}, filter = 1, gain = 0;
        bool ringing = false;
        void set(const Space &s);
        void add(const float *in, float *out, int frames); // Without a sound going in, in is null.
    } echoes[2];
    int echo = 0; // Which one hears the new sounds.
    Space around;
    std::vector<float> sent;
    struct Bed {
        std::vector<unsigned char> file;
        stb_vorbis *stream = nullptr;
        std::atomic<bool> ready{false};
        bool asked = false;
        float gain = 0, target = 0, speed = 1, filter = 1, low[4] = {};
    };
    std::string folder;
    std::vector<std::unique_ptr<Bank>> banks;
    std::vector<Clip> clips[sound::Count];
    std::string beds[bed::Count];
    Bed open_[bed::Count];
    std::vector<Jobs::Ticket> jobs;
    Voice list[voices];
    mutable std::mutex lock;
    int numbers = 0;
    std::atomic<bool> playing{true};
    std::atomic<float> loud{1};
    float world = 1, level = 1, peak = 0; // Fades of the pause and of the volume, and the limiter.
    std::vector<float> scratch;
    static float filterOf(float cutoff);
    void load(Bank &bank, const std::string &path, bool half);
};
