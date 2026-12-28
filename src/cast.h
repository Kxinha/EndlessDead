#pragma once
#include "avatar.h"
#include "sounds.h"
#include <map>
#include <memory>

// One line of assets/characters.txt and the lines below it.
struct Character {
    enum Group { Nobody, Man, Woman, Undead }; // Nobody: only for tests, not on the page of src/people.h.
    std::string name, file; // Without a file it uses the built-in body.
    int group = Nobody;
    std::string title; // As the player reads it.
    Stats stats;
    std::vector<Tint> colors;
    Voice voice;
};
// The characters that exist. Needs no window. Returns an empty text or the first error.
std::string readCharacters(const std::string &text, std::vector<Character> &out);
std::vector<Voice> undeadVoices(const std::vector<Character> &all); // In the order they come.

// Loads each body once, however many characters use it.
struct Cast {
    std::vector<Character> characters;
    std::vector<Voice> undead;
    std::string open(const std::string &folder); // Where characters.txt and the models are.
    // Null when there is no such character.
    const Character *find(const std::string &name) const;
    // Changes the look of an avatar. On error it keeps the previous one and returns the reason.
    std::string dress(Avatar &avatar, const Character &who);
    void close(); // After every avatar.

  private:
    std::string folder;
    std::map<std::string, std::unique_ptr<Body>> bodies;
    Body shared; // Clips that every body may use.
};
