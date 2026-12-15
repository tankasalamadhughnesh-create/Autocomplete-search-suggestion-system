#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "Graph.h"

struct Suggestion {
    std::string word;
    int count = 0;
    double probability = 0.0;  // P(word | previous word), or overall share for global completions
    bool contextual = true;    // false when the match came from the whole vocabulary
};

enum class Strategy { LocalGreedy, GlobalGreedy };

class Predictor {
public:
    explicit Predictor(const Graph& graph) : graph_(graph) {}

    // Autocomplete ----------------------------------------------------------
    // Most likely words to follow `previousWord` (empty previousWord = sentence start).
    std::vector<Suggestion> suggestNext(const std::string& previousWord, std::size_t k) const;
    // Complete a half-typed word. If previousWord is given, words that commonly follow it rank first.
    std::vector<Suggestion> complete(const std::string& prefix, const std::string& previousWord,
                                     std::size_t k) const;

    // Next-word strategies -------------------------------------------------
    // Highest-frequency follower. O(K) for K followers.
    std::string localNext(const std::string& current) const;
    // Looks `depth` words ahead and picks the follower that starts the most probable path.
    std::string globalNext(const std::string& current, int depth) const;

    // Sentence generation (returns words; stops at <END> or after maxLength generated words).
    std::vector<std::string> generate(const std::string& startWord, Strategy strategy,
                                      int depth = 3, std::size_t maxLength = 15) const;

private:
    using Memo = std::unordered_map<std::string, double>;

    double globalScore(const std::string& word, int depth, Memo& memo) const;
    std::string globalNextImpl(const std::string& current, int depth, Memo& memo) const;

    const Graph& graph_;
};
