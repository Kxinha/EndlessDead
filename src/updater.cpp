#include "updater.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <urlmon.h>
#else
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#endif

namespace fs = std::filesystem;

namespace {
// Platform file in bin/ that replaces this executable.
#if defined(_WIN32)
constexpr const char *platformFile = "EndlessDead64.exe";
#elif defined(__i386__)
constexpr const char *platformFile = "EndlessDead32";
#else
constexpr const char *platformFile = "EndlessDead64";
#endif

struct Sha1 {
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    uint64_t length = 0;
    uint8_t buffer[64];
    size_t used = 0;
    static uint32_t rol(uint32_t v, int n) { return v << n | v >> (32 - n); }
    void block(const uint8_t *p) {
        uint32_t w[80];
        for (int i = 0; i < 16; i++)
            w[i] = uint32_t(p[4 * i]) << 24 | p[4 * i + 1] << 16 | p[4 * i + 2] << 8 | p[4 * i + 3];
        for (int i = 16; i < 80; i++)
            w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; i++) {
            uint32_t f, k;
            if (i < 20)
                f = (b & c) | (~b & d), k = 0x5A827999;
            else if (i < 40)
                f = b ^ c ^ d, k = 0x6ED9EBA1;
            else if (i < 60)
                f = (b & c) | (b & d) | (c & d), k = 0x8F1BBCDC;
            else
                f = b ^ c ^ d, k = 0xCA62C1D6;
            uint32_t t = rol(a, 5) + f + e + k + w[i];
            e = d, d = c, c = rol(b, 30), b = a, a = t;
        }
        h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e;
    }
    void update(const void *data, size_t size) {
        auto p = static_cast<const uint8_t *>(data);
        length += size;
        while (size) {
            size_t take = std::min(size, 64 - used);
            memcpy(buffer + used, p, take);
            used += take, p += take, size -= take;
            if (used == 64)
                block(buffer), used = 0;
        }
    }
    std::string hex() {
        uint64_t bits = length * 8;
        uint8_t pad = 0x80, zero = 0;
        update(&pad, 1);
        while (used != 56)
            update(&zero, 1);
        uint8_t tail[8];
        for (int i = 0; i < 8; i++)
            tail[i] = uint8_t(bits >> (56 - 8 * i));
        update(tail, 8);
        char out[41];
        for (int i = 0; i < 5; i++)
            snprintf(out + 8 * i, 9, "%08x", h[i]);
        return out;
    }
};

fs::path ownExecutable() {
#ifdef _WIN32
    wchar_t path[MAX_PATH * 4];
    DWORD n = GetModuleFileNameW(nullptr, path, sizeof path / sizeof *path);
    return n ? fs::path(std::wstring(path, n)) : fs::path();
#else
    std::error_code e;
    std::string path = fs::read_symlink("/proc/self/exe", e).string();
    // Linux marks a running file that was replaced. The new one sits at the original path.
    const std::string gone = " (deleted)";
    if (path.size() > gone.size() && !path.compare(path.size() - gone.size(), gone.size(), gone))
        path.resize(path.size() - gone.size());
    return path;
#endif
}

// Downloads url into path. Returns false on any network or HTTP error.
bool download(const std::string &url, const fs::path &path) {
    std::error_code e;
    fs::remove(path, e);
#ifdef _WIN32
    std::wstring wide(url.begin(), url.end()); // URLs here are plain ASCII
    return URLDownloadToFileW(nullptr, wide.c_str(), path.wstring().c_str(), 0, nullptr) == S_OK;
#else
    std::string out = path.string();
    const char *curl[] = {"curl", "-fsSL", "--max-time", "300", "--retry", "2", "-o", out.c_str(), url.c_str(),
                          nullptr};
    const char *wget[] = {"wget", "-q", "-T", "60", "-O", out.c_str(), url.c_str(), nullptr};
    for (const char **args : {curl, wget}) {
        pid_t pid;
        if (posix_spawnp(&pid, args[0], nullptr, nullptr, const_cast<char **>(args), environ))
            continue; // tool not installed
        int status = 0;
        waitpid(pid, &status, 0);
        return WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }
    return false;
#endif
}

std::string readAll(const fs::path &path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

// Value of the next "key": "value" pair at or after from, in GitHub's JSON.
std::string field(const std::string &json, const char *key, size_t &from) {
    std::string quoted = std::string("\"") + key + "\"";
    size_t at = json.find(quoted, from);
    if (at == std::string::npos)
        return {};
    at += quoted.size();
    while (at < json.size() && (json[at] == ' ' || json[at] == ':'))
        at++;
    if (at >= json.size() || json[at] != '"')
        return {};
    size_t end = json.find('"', at + 1);
    if (end == std::string::npos)
        return {};
    from = end + 1;
    return json.substr(at + 1, end - at - 1);
}

bool safeName(const std::string &name) {
    if (name.empty() || name[0] == '.')
        return false;
    for (char c : name)
        if (!isalnum((unsigned char)c) && !strchr("._-", c))
            return false;
    return true;
}

struct Entry {
    std::string name, sha, type;
};
// Lists a folder of the repository at a fixed commit.
bool list(const std::string &commit, const char *folder, std::vector<Entry> &out, const fs::path &temp) {
    std::string url = std::string("https://api.github.com/repos/") + Updater::repo + "/contents/" + folder +
                      "?ref=" + commit;
    if (!download(url, temp))
        return false;
    std::string json = readAll(temp);
    std::error_code e;
    fs::remove(temp, e);
    size_t at = 0;
    while (true) {
        Entry entry;
        entry.name = field(json, "name", at);
        if (entry.name.empty())
            break;
        entry.sha = field(json, "sha", at);
        entry.type = field(json, "type", at);
        out.push_back(entry);
    }
    return json.size() && json[0] == '[';
}
} // namespace

std::string Updater::blobHash(const std::string &path) {
    std::ifstream in(fs::u8path(path), std::ios::binary);
    if (!in)
        return {};
    in.seekg(0, std::ios::end);
    long long size = in.tellg();
    in.seekg(0);
    Sha1 sha;
    std::string header = "blob " + std::to_string(size);
    sha.update(header.c_str(), header.size() + 1); // includes the terminating zero
    char chunk[65536];
    while (in.read(chunk, sizeof chunk) || in.gcount())
        sha.update(chunk, size_t(in.gcount()));
    return sha.hex();
}

Updater::Updater() : self(ownExecutable().u8string()) {}

Updater::~Updater() {
    if (worker.joinable())
        worker.join();
}

void Updater::say(State s, const std::string &m) {
    {
        std::lock_guard<std::mutex> guard(lock);
        text = m;
    }
    now = s;
}

std::string Updater::message() {
    std::lock_guard<std::mutex> guard(lock);
    return text;
}

void Updater::run(void (Updater::*job)()) {
    State s = now;
    if (s == Checking || s == Downloading)
        return;
    if (worker.joinable())
        worker.join();
    worker = std::thread(job, this);
}

void Updater::check() { run(&Updater::doCheck); }
void Updater::install() {
    if (now == Available)
        run(&Updater::doInstall);
}

void Updater::doCheck() {
    say(Checking, "Procurando no GitHub...");
    fs::path exe = fs::u8path(self), dir = exe.parent_path();
    fs::path temp = fs::temp_directory_path() / "endlessdead-update.json";
    // Pin one commit so the listing and the downloads always match, even during a push.
    std::string json;
    if (download(std::string("https://api.github.com/repos/") + repo + "/branches/" + branch +
                     "?t=" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count()),
                 temp))
        json = readAll(temp);
    std::error_code e;
    fs::remove(temp, e);
    size_t at = json.find("\"commit\"");
    std::string sha = at == std::string::npos ? "" : field(json, "sha", at);
    if (sha.size() != 40 || exe.empty())
        return say(Failed, "O GitHub não respondeu. Tente mais tarde");
    std::vector<Entry> bin, assets;
    if (!list(sha, "bin", bin, temp) || !list(sha, "bin/assets", assets, temp))
        return say(Failed, "O GitHub não respondeu. Tente mais tarde");
    std::lock_guard<std::mutex> guard(lock);
    commit = sha;
    count = 0;
    auto want = [&](const std::string &remote, const fs::path &local, const std::string &hash) {
        if (count < 32 && blobHash(local.u8string()) != hash)
            files[count++] = {remote, local.u8string(), hash};
    };
    for (auto &f : bin)
        if (f.type == "file" && f.name == platformFile)
            want("bin/" + f.name, exe, f.sha);
    for (auto &f : assets)
        if (f.type == "file" && safeName(f.name))
            want("bin/assets/" + f.name, dir / "assets" / f.name, f.sha);
    bool found = false;
    for (auto &f : bin)
        found = found || f.name == platformFile;
    if (!found)
        text = "O GitHub não tem versão para este sistema", now = Failed;
    else if (!count)
        text = "Você já tem a versão do GitHub", now = Current;
    else
        text = std::to_string(count) + (count == 1 ? " arquivo novo no GitHub" : " arquivos novos no GitHub"),
        now = Available;
}

void Updater::doInstall() {
    std::string sha;
    int total;
    File list[32];
    {
        std::lock_guard<std::mutex> guard(lock);
        sha = commit, total = count;
        std::copy(files, files + count, list);
    }
    std::error_code e;
    // First download everything next to its target, so a failure leaves the game untouched.
    for (int i = 0; i < total; i++) {
        say(Downloading, "Baixando " + std::to_string(i + 1) + " de " + std::to_string(total) + "...");
        fs::path target = fs::u8path(list[i].local), fresh = target;
        fresh += ".new";
        fs::create_directories(target.parent_path(), e);
        std::string url = std::string("https://raw.githubusercontent.com/") + repo + "/" + sha + "/" + list[i].remote;
        if (!download(url, fresh) || blobHash(fresh.u8string()) != list[i].sha) {
            for (int j = 0; j <= i; j++) {
                fs::path f = fs::u8path(list[j].local);
                f += ".new";
                fs::remove(f, e);
            }
            return say(Failed, "O download falhou. Sem internet ou sem permissão na pasta");
        }
    }
    fs::path exe = fs::u8path(self);
    for (int i = 0; i < total; i++) {
        fs::path target = fs::u8path(list[i].local), fresh = target;
        fresh += ".new";
        if (target == exe) {
            fs::permissions(fresh, fs::perms::owner_all | fs::perms::group_read | fs::perms::group_exec |
                                       fs::perms::others_read | fs::perms::others_exec, e);
#ifdef _WIN32
            // Windows cannot overwrite a running executable, but it can rename it.
            fs::path old = exe;
            old += ".old";
            fs::remove(old, e);
            fs::rename(exe, old, e);
#endif
        }
        fs::rename(fresh, target, e);
        if (e)
            return say(Failed, "Sem permissão para trocar os arquivos");
    }
    say(Ready, "Atualizado. Reinicie para usar");
}

void Updater::relaunch() {
    if (now != Ready)
        return;
    fs::path exe = fs::u8path(self);
#ifdef _WIN32
    std::wstring line = L"\"" + exe.wstring() + L"\"";
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(exe.wstring().c_str(), &line[0], nullptr, nullptr, FALSE, 0, nullptr,
                       exe.parent_path().wstring().c_str(), &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
#else
    std::string path = exe.string();
    char *args[] = {&path[0], nullptr};
    execv(path.c_str(), args);
#endif
}

void Updater::cleanup() {
    fs::path old = ownExecutable();
    old += ".old";
    std::error_code e;
    fs::remove(old, e);
}
