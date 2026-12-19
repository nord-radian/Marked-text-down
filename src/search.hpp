#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "document.hpp"
#include "layout.hpp"

namespace md {

struct Match {
    Pos begin;
    Pos end;
};

// Case-insensitive search for ASCII and Cyrillic. Matches can cross
// formatting boundaries within a paragraph or a single table cell.
std::vector<Match> find_all(const Document& doc, const std::string& query);

// Number of words in the document text (tables included, markup excluded).
std::size_t count_words(const Document& doc);

} // namespace md
