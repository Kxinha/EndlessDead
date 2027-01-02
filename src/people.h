#pragma once
#include "cast.h"
#include "itemui.h"

// Who the player is: the character and the name typed for it. Kept in character.ini, beside settings.ini.
struct Identity {
    std::string look, name;
    std::string address; // Of the last game of a friend (src/lobby.h).
    void load();
    void save() const;
};

// The page between Play and the maps: men or women, a face, the whole body and the name.
struct People {
    enum Answer { Stay, Back, Next };
    static constexpr int longest = 20; // Letters of a name.
    Identity who;
    const char *next = "Choose map"; // What comes after this page.

    void open(Cast &cast, bool remember); // remember: reads the last choice from the file.
    void prepare(); // Takes the photos. Call outside BeginMode2D, on each frame of the page.
    Answer draw(const Canvas &c, bool esc);
    const Character *chosen() const { return pick < 0 ? nullptr : &cast->characters[pick]; }
    const char *name() const; // The one typed, or the one of the character.
    void choose(const std::string &look); // Nothing when there is no such person.
    void close();

  private:
    Cast *cast = nullptr;
    int pick = -1, group = Character::Man; // pick: index in cast->characters.
    SearchField field;
    std::string error;
    Avatar body;
    int worn = -1; // Whose body it is.
    RenderTexture2D whole{};
    std::vector<RenderTexture2D> faces; // One for each character, made when its group is on show.
    float yaw = 0, grabbed = 0;
    bool turning = false;

    std::vector<int> listed() const;
    bool dress(int i);
    void shoot(RenderTexture2D &photo, int w, int h, float turn, bool face);
};
