#include "TextUtils.h"

#include <cctype>
#include <fstream>
#include <sstream>
#include <unordered_set>

namespace text {

namespace {

const std::unordered_set<std::string>& abbreviations() {
    static const std::unordered_set<std::string> abbr = {
        "mr", "mrs", "ms", "dr", "st", "jr", "sr", "vs", "mt", "prof", "capt", "col", "gen"};
    return abbr;
}

bool isAlpha(unsigned char c) { return std::isalpha(c) != 0; }
bool isDigit(unsigned char c) { return std::isdigit(c) != 0; }

// UTF-8 right single quote (U+2019), common in PDFs and ebooks.
bool isCurlyApostrophe(const std::string& s, size_t i) {
    return i + 2 < s.size() && static_cast<unsigned char>(s[i]) == 0xE2 &&
           static_cast<unsigned char>(s[i + 1]) == 0x80 &&
           static_cast<unsigned char>(s[i + 2]) == 0x99;
}

}  // namespace

std::string cleanWord(const std::string& word) {
    std::string cleaned;
    for (size_t i = 0; i < word.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(word[i]);
        if (isAlpha(c)) {
            cleaned += static_cast<char>(std::tolower(c));
        } else if (c == '\'' && !cleaned.empty() && i + 1 < word.size() &&
                   isAlpha(static_cast<unsigned char>(word[i + 1]))) {
            cleaned += '\'';
        }
    }
    return cleaned;
}

std::vector<Sentence> splitSentences(const std::string& s) {
    std::vector<Sentence> sentences;
    Sentence current;
    std::string word;

    auto flushWord = [&]() {
        if (!word.empty()) {
            current.push_back(word);
            word.clear();
        }
    };
    auto endSentence = [&]() {
        flushWord();
        if (!current.empty()) {
            sentences.push_back(std::move(current));
            current.clear();
        }
    };

    const size_t n = s.size();
    for (size_t i = 0; i < n; ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);

        if (isAlpha(c)) {
            word += static_cast<char>(std::tolower(c));
            continue;
        }

        // Apostrophes: keep when inside a word ("don't"), otherwise they are quotes.
        bool curly = isCurlyApostrophe(s, i);
        if (c == '\'' || curly) {
            size_t after = i + (curly ? 3 : 1);
            if (!word.empty() && after < n && isAlpha(static_cast<unsigned char>(s[after]))) {
                word += '\'';
            } else {
                flushWord();
            }
            if (curly) i += 2;
            continue;
        }

        if (c == '-') {
            // Hyphen at the end of a line: join the two halves of the word.
            size_t j = i + 1;
            while (j < n && (s[j] == ' ' || s[j] == '\t' || s[j] == '\r')) ++j;
            if (!word.empty() && j < n && s[j] == '\n') {
                ++j;
                while (j < n && (s[j] == ' ' || s[j] == '\t' || s[j] == '\r')) ++j;
                if (j < n && isAlpha(static_cast<unsigned char>(s[j]))) {
                    i = j - 1;  // continue the same word on the next line
                    continue;
                }
            }
            flushWord();  // normal hyphen: "well-known" -> "well", "known"
            continue;
        }

        if (c == '.' || c == '!' || c == '?') {
            if (c == '.') {
                bool decimal = i > 0 && isDigit(static_cast<unsigned char>(s[i - 1])) &&
                               i + 1 < n && isDigit(static_cast<unsigned char>(s[i + 1]));
                if (decimal || abbreviations().count(word)) {
                    flushWord();
                    continue;
                }
            }
            endSentence();
            continue;
        }

        if (c == '\n') {
            // Blank line (paragraph / heading break) ends a sentence; single newline is a space.
            size_t j = i + 1;
            while (j < n && (s[j] == ' ' || s[j] == '\t' || s[j] == '\r')) ++j;
            if (j < n && s[j] == '\n') {
                endSentence();
                i = j;
            } else {
                flushWord();
            }
            continue;
        }

        // Everything else (spaces, commas, digits, quotes, non-ASCII bytes...) separates words.
        flushWord();
    }
    endSentence();
    return sentences;
}

bool readFile(const std::string& path, std::string& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return false;
    std::ostringstream buffer;
    buffer << file.rdbuf();
    out = buffer.str();
    return true;
}

}  // namespace text
