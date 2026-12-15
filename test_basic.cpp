#include <iostream>
#include <string>

#include "Graph.h"
#include "Predictor.h"
#include "TextUtils.h"

static int failures = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

static std::string flat(const std::vector<text::Sentence>& ss) {
    std::string out;
    for (const auto& s : ss) {
        for (const auto& w : s) out += w + " ";
        out += "| ";
    }
    return out;
}

static void testTokenizer() {
    CHECK(text::cleanWord("Hello,") == "hello");
    CHECK(text::cleanWord("DON'T!") == "don't");

    // hard-wrapped lines are one sentence; terminators split sentences
    CHECK(flat(text::splitSentences("The quick brown\nfox. It ran away!")) ==
          "the quick brown fox | it ran away | ");

    // abbreviations and decimals don't end sentences
    CHECK(flat(text::splitSentences("Mr. Holmes paid 3.5 pounds.")) ==
          "mr holmes paid pounds | ");

    // hyphen at end of line re-joins the word; normal hyphen splits
    CHECK(flat(text::splitSentences("an inves-\ntigation of well-known facts.")) ==
          "an investigation of well known facts | ");

    // apostrophes: kept inside words, dropped as quotes; curly apostrophe works
    CHECK(flat(text::splitSentences("'Don't go,' he said.")) == "don't go he said | ");
    CHECK(flat(text::splitSentences("It\xE2\x80\x99s fine.")) == "it's fine | ");

    // blank line ends a sentence (headings)
    CHECK(flat(text::splitSentences("A Title\n\nBody text here.")) == "a title | body text here | ");
}

static void testGraph() {
    Graph g;
    g.loadFromText("the cat sat. the cat ran. the dog sat.");
    CHECK(g.vocabularySize() == 5);
    CHECK(g.nextWords("the").at("cat") == 2);
    CHECK(g.totalOutgoing("the") == 3);
    CHECK(g.nextWords(Graph::START).at("the") == 3);
    CHECK(g.nextWords("sat").at(Graph::END) == 2);
    CHECK(g.nextWords("zzz").empty());
    auto top = g.topNext("the", 1);
    CHECK(top.size() == 1 && top[0].first == "cat");
    auto comp = g.completePrefix("s", 5);
    CHECK(comp.size() == 1 && comp[0].first == "sat");
}

static void testPredictor() {
    // local greedy picks the most frequent follower ("a"), but global look-ahead
    // prefers "b" because the path through "a" is much less certain afterwards.
    Graph g;
    g.loadFromText("x a c. x a d. x a e. x a g. x b f. x b f.");
    Predictor p(g);
    CHECK(p.localNext("x") == "a");
    CHECK(p.globalNext("x", 1) == "a");
    CHECK(p.globalNext("x", 2) == "b");
    CHECK(p.localNext("unknown") == Graph::END);

    auto words = p.generate("x", Strategy::GlobalGreedy, 2, 10);
    CHECK(words.size() == 3 && words[1] == "b" && words[2] == "f");

    auto s = p.suggestNext("x", 2);
    CHECK(s.size() == 2 && s[0].word == "a" && s[0].count == 4);

    auto c = p.complete("b", "x", 3);
    CHECK(!c.empty() && c[0].word == "b" && c[0].contextual);
}

int main() {
    testTokenizer();
    testGraph();
    testPredictor();
    if (failures == 0) std::cout << "All tests passed.\n";
    return failures == 0 ? 0 : 1;
}
