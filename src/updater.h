#pragma once
// Optional update from the GitHub repository. The ready-made files in bin/ of the main branch are
// compared with the installed ones by their Git hash, and only the different ones are downloaded.
// Every download is checked against that hash before it replaces anything. No Raylib here.
// Linux downloads with curl (or wget), Windows with URLDownloadToFile.
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct Updater {
    enum State { Idle, Checking, Current, Available, Downloading, Ready, Failed };
    static constexpr const char *repo = "Kxinha/EndlessDead", *branch = "main";

    Updater();
    ~Updater();
    // Both run on a background thread and return at once.
    void check();
    void install();
    State state() const { return now; }
    std::string message();
    // After Ready: starts the new executable. Call after the window is closed.
    void relaunch();
    // Removes the executable left behind by an update on Windows.
    static void cleanup();
    // Git blob hash (SHA-1 of "blob <size>\0" + data), or empty when the file cannot be read.
    static std::string blobHash(const std::string &path);

  private:
    std::atomic<State> now{Idle};
    std::mutex lock;
    std::string text, commit, self; // self: this executable, found before any update renames it
    struct File {
        std::string remote, local, sha;
    };
    std::vector<File> files; // What is different on GitHub. Versions up to 0.9.3 stopped at 32 (docs/sons.md).
    std::thread worker;
    void run(void (Updater::*job)());
    void say(State s, const std::string &m);
    void doCheck();
    void doInstall();
};
