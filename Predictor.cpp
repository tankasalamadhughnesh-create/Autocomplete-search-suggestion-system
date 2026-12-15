#include "Predictor.h"

#include <algorithm>

std::vector<Suggestion> Predictor::suggestNext(const std::string& previousWord,
                                               std::size_t k) const {
    const std::string& from = previousWord.empty() ? Graph::START : previousWord;
    const int total = graph_.totalOutgoing(from);
    std::vector<Suggestion> out;
    for (const auto& wc : graph_.topNext(from, k)) {
        out.push_back({wc.first, wc.second, total ? double(wc.second) / total : 0.0, true});
    }
    return out;
}

std::vector<Suggestion> Predictor::complete(const std::string& prefix,
                                            const std::string& previousWord,
                                            std::size_t k) const {
    std::vector<Suggestion> out;

    // 1) words that actually follow previousWord and match the prefix
    if (!previousWord.empty()) {
        const int total = graph_.totalOutgoing(previousWord);
        std::vector<Graph::WordCount> matches;
        for (const auto& e : graph_.nextWords(previousWord)) {
            if (e.first != Graph::END && e.first.compare(0, prefix.size(), prefix) == 0) {
                matches.push_back(e);
            }
        }
        std::sort(matches.begin(), matches.end(), [](const auto& a, const auto& b) {
            return a.second != b.second ? a.second > b.second : a.first < b.first;
        });
        for (const auto& m : matches) {
            if (out.size() >= k) break;
            out.push_back({m.first, m.second, total ? double(m.second) / total : 0.0, true});
        }
    }

    // 2) fill the rest from the whole vocabulary
    if (out.size() < k) {
        const double tokens = static_cast<double>(std::max<long long>(1, graph_.totalTokens()));
        for (const auto& wc : graph_.completePrefix(prefix, k + out.size())) {
            if (out.size() >= k) break;
            bool dup = std::any_of(out.begin(), out.end(),
                                   [&](const Suggestion& s) { return s.word == wc.first; });
            if (!dup) out.push_back({wc.first, wc.second, wc.second / tokens, false});
        }
    }
    return out;
}

std::string Predictor::localNext(const std::string& current) const {
    std::string best = Graph::END;
    int bestFreq = -1;
    for (const auto& e : graph_.nextWords(current)) {
        if (e.second > bestFreq || (e.second == bestFreq && e.first < best)) {
            bestFreq = e.second;
            best = e.first;
        }
    }
    return best;
}

// Best probability of any path of up to `depth` more words starting after `word`.
double Predictor::globalScore(const std::string& word, int depth, Memo& memo) const {
    if (depth <= 0) return 1.0;
    const auto& nexts = graph_.nextWords(word);
    if (nexts.empty()) return 1.0;

    const std::string key = word + '\x01' + std::to_string(depth);
    auto cached = memo.find(key);
    if (cached != memo.end()) return cached->second;

    const double total = graph_.totalOutgoing(word);
    double best = 0.0;
    for (const auto& e : nexts) {
        best = std::max(best, (e.second / total) * globalScore(e.first, depth - 1, memo));
    }
    memo[key] = best;
    return best;
}

std::string Predictor::globalNextImpl(const std::string& current, int depth, Memo& memo) const {
    const auto& nexts = graph_.nextWords(current);
    if (nexts.empty()) return Graph::END;

    const double total = graph_.totalOutgoing(current);
    std::string bestWord = Graph::END;
    double bestScore = -1.0;
    for (const auto& e : nexts) {
        double score = (e.second / total) * globalScore(e.first, depth - 1, memo);
        if (score > bestScore || (score == bestScore && e.first < bestWord)) {
            bestScore = score;
            bestWord = e.first;
        }
    }
    return bestWord;
}

std::string Predictor::globalNext(const std::string& current, int depth) const {
    Memo memo;
    return globalNextImpl(current, std::max(depth, 1), memo);
}

std::vector<std::string> Predictor::generate(const std::string& startWord, Strategy strategy,
                                             int depth, std::size_t maxLength) const {
    std::vector<std::string> words;
    std::string current = startWord.empty() ? Graph::START : startWord;
    if (!startWord.empty()) words.push_back(startWord);

    Memo memo;  // shared across steps: scores don't change while generating
    for (std::size_t i = 0; i < maxLength; ++i) {
        std::string next = (strategy == Strategy::LocalGreedy)
                               ? localNext(current)
                               : globalNextImpl(current, std::max(depth, 1), memo);
        if (next == Graph::END) break;
        words.push_back(next);
        current = next;
    }
    return words;
}
