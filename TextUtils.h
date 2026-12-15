#pragma once

#include <string>
#include <vector>

namespace text {

using Sentence = std::vector<std::string>;

// Lowercases a single word and keeps only a-z plus inner apostrophes.
std::string cleanWord(const std::string& word);

// Turns raw text into sentences made of cleaned words.
//  - sentence ends at . ! ? (but not after abbreviations such as "Mr." or in "3.5")
//  - a blank line also ends a sentence (headings, paragraphs)
//  - hard line wraps inside a sentence are treated as plain spaces
//  - words hyphenated across a line break ("inves-\ntigation") are re-joined
//  - apostrophes inside words are kept ("don't", "holmes's")
std::vector<Sentence> splitSentences(const std::string& rawText);

// Reads a whole file into `out`. Returns false if the file can't be opened.
bool readFile(const std::string& path, std::string& out);

}  // namespace text
