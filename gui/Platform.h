#ifndef GUI_PLATFORM_H
#define GUI_PLATFORM_H

#include <cstddef>
#include <string>

// The two small things the GUI needs straight from Windows.
// They live in their own file because <windows.h> defines macros such as TEXT, which would break
// other code (Ui::TEXT). Only Platform.cpp includes <windows.h>.

// Finds a file that windres built into chess_gui.exe (see gui/chess_gui.rc), e.g. "FONT_REGULAR".
// On success 'data' points at the bytes (valid until the program ends) and 'size' is their length.
// Returns false if there is no such resource (or on systems other than Windows).
bool findEmbeddedResource(const char* name, const void*& data, std::size_t& size);

// Shows an error in a message box (Windows), or prints it (elsewhere). The GUI has no console window.
void showErrorBox(const std::string& message);

#endif
