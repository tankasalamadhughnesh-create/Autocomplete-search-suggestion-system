#include "Graph.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

const std::string Graph::START = "<START>";
const std::string Graph::END = "<END>";

namespace {

bool byCountThenAlpha(const Graph::WordCount& a, const Graph::WordCount& b) {
    if (a.second != b.second) return a.second > b.second;
    return a.first < b.first;
}

}  // namespace

void Graph::addEdge(const std::string& from, const std::string& to) {
    ++adj_[from][to];
    ++totals_[from];
    if (to != END) {
        ++wordFreq_[to];
        ++totalTokens_;
    }
}

void Graph::addSentence(const text::Sentence& words) {
    if (words.empty()) return;
    std::string prev = START;
    for (const auto& w : words) {
        addEdge(prev, w);
        prev = w;
    }
    addEdge(prev, END);
}

std::size_t Graph::loadFromText(const std::string& rawText) {
    auto sentences = text::splitSentences(rawText);
    for (const auto& s : sentences) addSentence(s);
    return sentences.size();
}

std::size_t Graph::loadFromFile(const std::string& path) {
    std::string content;
    if (!text::readFile(path, content)) {
        throw std::runtime_error("could not open dataset file: " + path);
    }
    return loadFromText(content);
}

const Graph::EdgeMap& Graph::nextWords(const std::string& word) const {
    static const EdgeMap empty;
    auto it = adj_.find(word);
    return it == adj_.end() ? empty : it->second;
}

int Graph::totalOutgoing(const std::string& word) const {
    auto it = totals_.find(word);
    return it == totals_.end() ? 0 : it->second;
}

bool Graph::hasWord(const std::string& word) const {
    return wordFreq_.count(word) > 0;
}

std::vector<Graph::WordCount> Graph::topNext(const std::string& word, std::size_t k) const {
    const EdgeMap& edges = nextWords(word);
    std::vector<WordCount> v(edges.begin(), edges.end());
    k = std::min(k, v.size());
    std::partial_sort(v.begin(), v.begin() + k, v.end(), byCountThenAlpha);
    v.resize(k);
    return v;
}

std::vector<Graph::WordCount> Graph::completePrefix(const std::string& prefix,
                                                    std::size_t k) const {
    std::vector<WordCount> v;
    for (const auto& entry : wordFreq_) {
        if (entry.first.compare(0, prefix.size(), prefix) == 0) v.push_back(entry);
    }
    k = std::min(k, v.size());
    std::partial_sort(v.begin(), v.begin() + k, v.end(), byCountThenAlpha);
    v.resize(k);
    return v;
}

std::size_t Graph::edgeCount() const {
    std::size_t total = 0;
    for (const auto& node : adj_) total += node.second.size();
    return total;
}

void Graph::display(std::ostream& os, std::size_t maxNodes) const {
    os << "\n===== WORD TRANSITION GRAPH (first " << maxNodes << " nodes) =====\n";
    std::size_t shown = 0;
    for (const auto& node : adj_) {
        if (shown++ >= maxNodes) break;
        os << node.first << " -> ";
        for (const auto& edge : topNext(node.first, 8)) {
            os << "(" << edge.first << ", " << edge.second << ") ";
        }
        os << "\n";
    }
}
