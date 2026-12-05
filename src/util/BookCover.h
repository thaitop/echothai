#pragma once

#include <string>

// Thumb BMP path for this book at thumbPx height; false when the file type has
// no cover source (not EPUB/XTC, or TXT/MD without a companion image).
bool bookThumbPath(const std::string& bookPath, int thumbPx, std::string& out);

// Writes that thumb from the book's source. Blocking SD work with no UI; at
// most one book parser is alive during the call.
bool generateBookThumb(const std::string& bookPath, int thumbPx);
