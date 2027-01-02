#pragma once
#include "itemui.h"
#include "session.h"

// The page to play with friends (src/session.h): open a game, the ones on the same networks, an address to call and, once
// there is a game, who is in it and what its address is.
struct Lobby {
    enum Answer { Stay, Back, Choose, Resume, Setup, Leave }; // Choose: a map, for everybody.
    std::string message; // What went wrong.
    SearchField address; // The last one that was called stays there.
    std::string typed;   // It was called just now: to remember it. Whoever does it clears this.
    void remember(const std::string &last);

    Answer draw(const Canvas &c, Session &net, const char *own, bool esc);

  private:
    Answer outside(const Canvas &c, Session &net, bool esc);
    Answer waiting(const Canvas &c, Session &net, bool esc);
    Answer inside(const Canvas &c, Session &net, bool esc);
    void call(Session &net, const Address &to);
    std::string called; // As it was typed or chosen.
};
