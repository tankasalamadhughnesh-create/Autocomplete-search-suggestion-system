#pragma once

#include <cstddef>
#include <iosfwd>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "TextUtils.h"

// Directed, weighted word graph: edge (a -> b) is weighted by how often
// word b directly followed word a in the training text.
class Graph {
public:
    using EdgeMap = std::unordered_map<std::string, int>;
    using WordCount = std::pair<std::string, int>;

    static const std::string START;  // virtual word before the first word of a sentence
    static const std::string END;    // virtual word after the last word of a sentence

    // Training -------------------------------------------------------------
    void addEdge(const std::string& from, const std::string& to);  // O(1) average
    void addSentence(const text::Sentence& words);
    // Returns number of sentences learned. Throws std::runtime_error if the file can't be read.
    std::size_t loadFromFile(const std::string& path);
    std::size_t loadFromText(const std::string& rawText);

    // Queries ----------------------------------------------------------------
    const EdgeMap& nextWords(const std::string& word) const;  // empty map if unknown
    int totalOutgoing(const std::string& word) const;         // O(1)
    bool hasWord(const std::string& word) const;
    // Top-k followers of `word`, highest count first (ties: alphabetical).
    std::vector<WordCount> topNext(const std::string& word, std::size_t k) const;
    // Top-k known words starting with `prefix`, most frequent first.
    std::vector<WordCount> completePrefix(const std::string& prefix, std::size_t k) const;

    std::size_t vocabularySize() const { return wordFreq_.size(); }
    std::size_t edgeCount() const;
    long long totalTokens() const { return totalTokens_; }

    void display(std::ostream& os, std::size_t maxNodes = 20) const;

private:
    std::unordered_map<std::string, EdgeMap> adj_;      // word -> (next word -> frequency)
    std::unordered_map<std::string, int> totals_;       // word -> sum of outgoing frequencies
    std::unordered_map<std::string, int> wordFreq_;     // word -> times it appeared
    long long totalTokens_ = 0;
};
