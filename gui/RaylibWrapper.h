#ifndef GUI_RAYLIB_WRAPPER_H
#define GUI_RAYLIB_WRAPPER_H

// raylib has its own "Color" struct, and our chess engine (Piece.h) has "enum class Color".
// Both live in the global namespace, so they would clash. We put raylib inside namespace rl:
//   rl::Color  = raylib's RGBA colour        Color = our WHITE / BLACK side
//   rl::DrawText(...), rl::KEY_ENTER, ...    = everything else from raylib
//
// raylib also defines colour MACROS such as WHITE and BLACK. Macros ignore namespaces, so they
// would rewrite our Color::WHITE / Color::BLACK. We remove them below; the GUI uses the colours
// defined in Ui.h instead.

#include <cstdarg>  // raylib.h includes <stdarg.h>; include it here first, outside the namespace

namespace rl {
#include <raylib.h>
#include <rlgl.h>
}

// raylib's colour macros (see above)
#undef LIGHTGRAY
#undef GRAY
#undef DARKGRAY
#undef YELLOW
#undef GOLD
#undef ORANGE
#undef PINK
#undef RED
#undef MAROON
#undef GREEN
#undef LIME
#undef DARKGREEN
#undef SKYBLUE
#undef BLUE
#undef DARKBLUE
#undef PURPLE
#undef VIOLET
#undef DARKPURPLE
#undef BEIGE
#undef BROWN
#undef DARKBROWN
#undef WHITE
#undef BLACK
#undef BLANK
#undef MAGENTA
#undef RAYWHITE

#endif
