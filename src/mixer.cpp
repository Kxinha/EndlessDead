#include "mixer.h"
#include "gait.h"
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>
#define STB_VORBIS_HEADER_ONLY
#include "../vendor/raylib-5.5/src/external/stb_vorbis.c" // Compiled in raudio.c, inside Raylib.

namespace {
std::vector<unsigned char> readFile(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(in), {});
}
} // namespace

SoundMixer::~SoundMixer() {
    for (auto &j : jobs)
        Jobs::shared().finish(j);
    for (Bed &b : open_)
        if (b.stream)
            stb_vorbis_close(b.stream);
}
float SoundMixer::filterOf(float cutoff) { return cutoff >= 16000 ? 1 : 1 - expf(-2 * pi * cutoff / rate); }

void SoundMixer::load(Bank &bank, const std::string &path, bool half) {
    const std::vector<unsigned char> file = readFile(path);
    int error = 0;
    stb_vorbis *v = file.empty() ? nullptr : stb_vorbis_open_memory(file.data(), int(file.size()), &error, nullptr);
    if (!v)
        return;
    const int length = int(stb_vorbis_stream_length_in_samples(v));
    std::vector<int16_t> &to = bank.samples;
    to.reserve(half ? length / 2 + 1 : length);
    short block[4096];
    int carry = 0;
    bool odd = false;
    while (const int n = stb_vorbis_get_samples_short_interleaved(v, 1, block, 4096)) {
        if (!half)
            to.insert(to.end(), block, block + n);
        else
            for (int i = 0; i < n; ++i) { // What is heard from afar has no treble: half of the samples.
                if (odd)
                    to.push_back(int16_t((carry + block[i]) / 2));
                carry = block[i], odd = !odd;
            }
    }
    stb_vorbis_close(v);
    bank.rate = half ? .5f : 1;
    bank.ready.store(true, std::memory_order_release);
}
std::string SoundMixer::open(const std::string &where) {
    folder = where;
    std::ifstream in(folder + "/sounds.txt");
    if (!in)
        return "Could not open " + folder + "/sounds.txt";
    std::vector<std::string> files;
    std::string line, error;
    while (std::getline(in, line)) {
        std::istringstream words(line);
        std::string how, name, file;
        int first = 0, length = 0;
        if (!(words >> how) || how[0] == '#')
            continue;
        words >> name >> file;
        if (how == "stream") {
            for (int i = 0; i < bed::Count; ++i)
                if (name == bed::names[i])
                    beds[i] = folder + "/snd_" + file + ".ogg";
            continue;
        }
        words >> first >> length;
        int id = 0;
        while (id < sound::Count && name != sound::names[id])
            ++id;
        if (!words || id == sound::Count) {
            error = "sounds.txt: " + line;
            continue;
        }
        const size_t k = size_t(std::find(files.begin(), files.end(), file) - files.begin());
        if (k == files.size())
            files.push_back(file), banks.push_back(std::make_unique<Bank>());
        clips[id].push_back({banks[k].get(), first, length});
    }
    for (size_t k = 0; k < files.size(); ++k) {
        Bank *bank = banks[k].get();
        const std::string path = folder + "/snd_" + files[k] + ".ogg";
        const bool half = files[k] == "horror" || files[k] == "machines";
        jobs.push_back(Jobs::shared().later([this, bank, path, half] { load(*bank, path, half); }));
    }
    return error;
}
bool SoundMixer::ready() const {
    return std::all_of(jobs.begin(), jobs.end(), [](const Jobs::Ticket &j) { return Jobs::done(j); });
}
void SoundMixer::wait() {
    for (auto &j : jobs)
        Jobs::shared().finish(j);
}
float SoundMixer::seconds(sound::Id id, int take) const { return float(clips[id][take].length) / rate; }
size_t SoundMixer::bytes() const {
    size_t n = 0;
    for (auto &b : banks)
        n += b->ready ? b->samples.size() * sizeof(int16_t) : 0;
    for (const Bed &b : open_)
        n += b.ready ? b.file.size() : 0;
    return n;
}
int SoundMixer::play(sound::Id id, int take, const Hearing &h, bool interface, bool loop, float from) {
    if (id >= sound::Count || take >= takes(id) || h.gain < .0005f)
        return 0;
    const Clip &clip = clips[id][take];
    if (!clip.bank->ready.load(std::memory_order_acquire))
        return 0;
    std::lock_guard<std::mutex> guard(lock);
    // A free voice, or the quietest of those that end by themselves.
    Voice *best = nullptr;
    for (Voice &v : list) {
        if (!v.clip) {
            best = &v;
            break;
        }
        if (!v.loop && !v.interface && (!best || v.toLeft + v.toRight < best->toLeft + best->toRight))
            best = &v;
    }
    if (!best || (best->clip && best->toLeft + best->toRight > h.gain))
        return 0;
    Voice &v = *best;
    v = {};
    v.clip = &clip;
    v.number = ++numbers;
    v.at = double(from) * clip.length * clip.bank->rate;
    v.pitch = h.pitch;
    v.interface = interface, v.loop = loop, v.echo = h.echo;
    v.filter = filterOf(h.cutoff);
    const float angle = (std::clamp(h.pan, -1.f, 1.f) + 1) * pi / 4;
    v.toLeft = h.gain * cosf(angle) * 1.4142f, v.toRight = h.gain * sinf(angle) * 1.4142f;
    if (!loop) // A loop comes in from silence.
        v.left = v.toLeft, v.right = v.toRight;
    return v.number;
}
void SoundMixer::change(int voice, const Hearing &h) {
    std::lock_guard<std::mutex> guard(lock);
    for (Voice &v : list)
        if (v.clip && v.number == voice) {
            const float angle = (std::clamp(h.pan, -1.f, 1.f) + 1) * pi / 4;
            v.toLeft = h.gain * cosf(angle) * 1.4142f, v.toRight = h.gain * sinf(angle) * 1.4142f;
            v.filter = filterOf(h.cutoff), v.echo = h.echo, v.pitch = h.pitch;
        }
}
void SoundMixer::stop(int voice, float seconds) {
    std::lock_guard<std::mutex> guard(lock);
    for (Voice &v : list)
        if (v.clip && v.number == voice)
            v.fading = 1 / std::max(.01f, seconds);
}
void SoundMixer::silence() {
    std::lock_guard<std::mutex> guard(lock);
    for (Voice &v : list)
        if (v.clip && !v.interface)
            v.fading = 5;
}
int SoundMixer::busy() const {
    std::lock_guard<std::mutex> guard(lock);
    return int(std::count_if(list, list + voices, [](const Voice &v) { return v.clip; }));
}
void SoundMixer::Echo::set(const Space &s) {
    // Tuned for a hall of 20 m. A smaller room answers sooner and closer together.
    constexpr int base[lines] = {1123, 1279, 1433, 1601, 1777, 1949, 2137, 2341};
    const float scale = std::clamp(.2f + s.size * .04f, .25f, 1.f);
    ring.assign(size_t(lines) * most, 0.f);
    float mean = 0;
    for (int i = 0; i < lines; ++i) {
        length[i] = int(base[i] * scale) | 1;
        keep[i] = powf(10, -3.f * length[i] / (std::max(.1f, s.seconds) * rate));
        mean += keep[i] / lines;
        at[i] = 0, low[i] = 0;
    }
    filter = .25f + .65f * std::clamp(s.treble, 0.f, 1.f);
    gain = s.wet * sqrtf(1 - mean * mean); // A long echo is not a loud one.
    ringing = false;
}
void SoundMixer::Echo::add(const float *in, float *out, int frames) {
    if (gain <= 0 || (!in && !ringing))
        return;
    float loudest = 0;
    for (int n = 0; n < frames; ++n) {
        float v[lines], sum = 0;
        for (int i = 0; i < lines; ++i) {
            const float x = ring[size_t(i) * most + at[i]];
            low[i] += (x - low[i]) * filter;
            v[i] = low[i] * keep[i];
            sum += v[i];
        }
        const float a = v[0] - v[2] + v[4] - v[6], b = v[1] - v[3] + v[5] - v[7];
        out[2 * n] += a * gain, out[2 * n + 1] += b * gain;
        loudest = std::max(loudest, fabsf(a) + fabsf(b));
        const float x = in ? in[n] * .5f : 0;
        sum *= 2.f / lines;
        for (int i = 0; i < lines; ++i) {
            ring[size_t(i) * most + at[i]] = v[i] - sum + (i & 1 ? -x : x);
            if (++at[i] >= length[i])
                at[i] = 0;
        }
    }
    ringing = in || loudest > 1e-5f;
}
void SoundMixer::space(const Space &s) {
    if (fabsf(s.seconds - around.seconds) < .02f && fabsf(s.wet - around.wet) < .004f && fabsf(s.size - around.size) < .5f &&
        fabsf(s.treble - around.treble) < .03f)
        return;
    std::lock_guard<std::mutex> guard(lock);
    around = s;
    echo ^= 1;
    echoes[echo].set(s);
}
void SoundMixer::ambience(bed::Id id, float gain, float cutoff, float seconds) {
    Bed &b = open_[id];
    if (gain > 0 && !b.asked && !beds[id].empty()) { // Read the first time it is needed.
        b.asked = true;
        jobs.push_back(Jobs::shared().later([&b, path = beds[id]] {
            b.file = readFile(path);
            int error = 0;
            b.stream = b.file.empty() ? nullptr : stb_vorbis_open_memory(b.file.data(), int(b.file.size()), &error, nullptr);
            b.ready.store(b.stream != nullptr, std::memory_order_release);
        }));
    }
    std::lock_guard<std::mutex> guard(lock);
    b.target = gain;
    b.speed = 1 / std::max(.05f, seconds);
    b.filter = filterOf(cutoff);
}
void SoundMixer::render(float *out, int frames) {
    std::memset(out, 0, sizeof(float) * 2 * frames);
    std::lock_guard<std::mutex> guard(lock);
    const float time = float(frames) / rate;
    // A pause fades the game out and then freezes it.
    const float worldTo = std::clamp(world + (playing ? time : -time) * 5, 0.f, 1.f);
    sent.assign(size_t(frames), 0.f);
    bool sending = false;
    for (Voice &v : list) {
        if (!v.clip || (!v.interface && world == 0 && worldTo == 0))
            continue;
        const Clip &c = *v.clip;
        const int16_t *from = c.bank->samples.data() + int(c.first * c.bank->rate);
        const int length = std::min(int(c.length * c.bank->rate), int(c.bank->samples.size()) - int(c.first * c.bank->rate)) - 1;
        const float fadeTo = std::max(0.f, v.fade - v.fading * time);
        const float a = v.fade * (v.interface ? 1 : world) / 32768, b = fadeTo * (v.interface ? 1 : worldTo) / 32768;
        float left = v.left * a, right = v.right * a;
        const float dl = (v.toLeft * b - left) / frames, dr = (v.toRight * b - right) / frames;
        const double step = double(v.pitch) * c.bank->rate;
        const float wet = v.interface ? 0 : .5f * v.echo;
        sending |= wet > 0;
        for (int i = 0; i < frames; ++i) {
            int k = int(v.at);
            if (k >= length) {
                if (!v.loop || length < 2) {
                    v.clip = nullptr;
                    break;
                }
                v.at -= length, k = int(v.at);
            }
            const float t = float(v.at - k);
            float s = from[k] + (from[k + 1] - from[k]) * t;
            if (v.filter < 1) {
                v.low[0] += (s - v.low[0]) * v.filter;
                v.low[1] += (v.low[0] - v.low[1]) * v.filter;
                s = v.low[1];
            }
            out[2 * i] += s * left, out[2 * i + 1] += s * right;
            sent[i] += s * (left + right) * wet;
            left += dl, right += dr;
            v.at += step;
        }
        v.left = v.toLeft, v.right = v.toRight, v.fade = fadeTo;
        if (fadeTo <= 0)
            v.clip = nullptr;
    }
    world = worldTo;
    for (int k : {0, 1})
        echoes[k].add(sending && k == echo ? sent.data() : nullptr, out, frames);
    scratch.resize(size_t(frames) * 2);
    for (Bed &b : open_) {
        if (!b.ready.load(std::memory_order_acquire) || (b.gain == 0 && b.target == 0))
            continue;
        const float to = b.gain < b.target ? std::min(b.target, b.gain + time * b.speed * std::max(.05f, b.target))
                                           : std::max(b.target, b.gain - time * b.speed * std::max(.05f, b.gain + .1f));
        int have = 0;
        for (int empty = 0; have < frames && empty < 2;) {
            const int n = stb_vorbis_get_samples_float_interleaved(b.stream, 2, scratch.data() + 2 * have, 2 * (frames - have));
            have += n;
            if (!n)
                stb_vorbis_seek_start(b.stream), ++empty; // The end joins the beginning (scripts/sons.py).
        }
        float gain = b.gain;
        const float d = (to - b.gain) / frames;
        for (int i = 0; i < have; ++i, gain += d)
            for (int side : {0, 1}) {
                float s = scratch[2 * i + side];
                if (b.filter < 1) {
                    float *low = b.low + 2 * side;
                    low[0] += (s - low[0]) * b.filter;
                    low[1] += (low[0] - low[1]) * b.filter;
                    s = low[1];
                }
                out[2 * i + side] += s * gain;
            }
        b.gain = to;
    }
    // The volume, and a limiter: many loud things at once get quieter together instead of breaking up.
    const float want = loud, d = (want - level) / frames, release = expf(-1.f / (.25f * rate));
    for (int i = 0; i < frames; ++i) {
        level += d;
        float &l = out[2 * i], &r = out[2 * i + 1];
        l *= level, r *= level;
        peak = std::max(std::max(fabsf(l), fabsf(r)), peak * release);
        if (peak > .89f)
            l *= .89f / peak, r *= .89f / peak;
    }
    level = want;
}
