#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "Graph.h"
#include "Predictor.h"
#include "TextUtils.h"

namespace {

struct Options {
    std::string dataset = "data/sample_corpus.txt";
    int depth = 3;
    std::size_t top = 5;
    std::size_t maxLength = 15;
};

void printUsage(const char* prog) {
    std::cout << "Usage: " << prog << " [dataset.txt] [--depth N] [--top K] [--max-len N]\n"
              << "  dataset.txt   plain-text training file (default: data/sample_corpus.txt)\n"
              << "                PDFs must be converted first: python3 tools/pdf_to_txt.py book.pdf\n"
              << "  --depth N     look-ahead depth for the global strategy (default 3)\n"
              << "  --top K       number of suggestions to show (default 5)\n"
              << "  --max-len N   max words in a generated sentence (default 15)\n";
}

void printHelp() {
    std::cout << "\nType text to get suggestions:\n"
              << "  \"the detective \"   (trailing space)  -> likely next words\n"
              << "  \"the detective sp\" (half-typed word) -> completions\n"
              << "Commands:\n"
              << "  :gen [word]    generate a sentence with local and global greedy\n"
              << "  :graph <word>  show outgoing edges of a word\n"
              << "  :depth N       set global look-ahead depth\n"
              << "  :top K         set number of suggestions\n"
              << "  :stats         dataset statistics\n"
              << "  :help          this message\n"
              << "  :quit          exit\n\n";
}

bool endsWith(const std::string& s, const std::string& suffix) {
    if (s.size() < suffix.size()) return false;
    std::string tail = s.substr(s.size() - suffix.size());
    std::transform(tail.begin(), tail.end(), tail.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return tail == suffix;
}

bool parseArgs(int argc, char** argv, Options& opt) {
    bool datasetSet = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto needValue = [&](const char* name) -> const char* {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for " << name << "\n";
                return nullptr;
            }
            return argv[++i];
        };
        if (a == "-h" || a == "--help") return false;
        if (a == "--depth") {
            const char* v = needValue("--depth");
            if (!v) return false;
            opt.depth = std::max(1, std::atoi(v));
        } else if (a == "--top") {
            const char* v = needValue("--top");
            if (!v) return false;
            opt.top = static_cast<std::size_t>(std::max(1, std::atoi(v)));
        } else if (a == "--max-len") {
            const char* v = needValue("--max-len");
            if (!v) return false;
            opt.maxLength = static_cast<std::size_t>(std::max(1, std::atoi(v)));
        } else if (!a.empty() && a[0] == '-') {
            std::cerr << "Unknown option: " << a << "\n";
            return false;
        } else if (!datasetSet) {
            opt.dataset = a;
            datasetSet = true;
        } else {
            std::cerr << "Unexpected argument: " << a << "\n";
            return false;
        }
    }
    return true;
}

std::string join(const std::vector<std::string>& words) {
    std::string s;
    for (size_t i = 0; i < words.size(); ++i) {
        if (i) s += ' ';
        s += words[i];
    }
    return s;
}

void printSuggestions(const std::vector<Suggestion>& list, const std::string& heading) {
    if (list.empty()) {
        std::cout << "  (no suggestions)\n";
        return;
    }
    std::cout << "  " << heading << "\n";
    int rank = 1;
    for (const auto& s : list) {
        std::string label = (s.word == Graph::END) ? "(end of sentence)" : s.word;
        std::cout << "   " << rank++ << ". " << std::left << std::setw(18) << label
                  << std::right << std::setw(4) << s.count << "x  " << std::fixed
                  << std::setprecision(1) << s.probability * 100.0 << "%"
                  << (s.contextual ? "" : "  (any context)") << "\n";
    }
}

void runGenerate(const Predictor& predictor, const std::string& rawWord, const Options& opt,
                 const Graph& graph) {
    std::string start = text::cleanWord(rawWord);
    if (!start.empty() && !graph.hasWord(start)) {
        std::cout << "  '" << start << "' is not in the dataset.\n";
        return;
    }
    auto local = predictor.generate(start, Strategy::LocalGreedy, opt.depth, opt.maxLength);
    auto global = predictor.generate(start, Strategy::GlobalGreedy, opt.depth, opt.maxLength);
    std::cout << "  local  greedy      : " << join(local) << "\n"
              << "  global greedy (d=" << opt.depth << "): " << join(global) << "\n";
}

void handleCommand(const std::string& line, Options& opt, const Graph& graph,
                   const Predictor& predictor, bool& running) {
    std::istringstream in(line);
    std::string cmd, arg;
    in >> cmd >> arg;

    if (cmd == ":quit" || cmd == ":q" || cmd == ":exit") {
        running = false;
    } else if (cmd == ":help" || cmd == ":h") {
        printHelp();
    } else if (cmd == ":stats") {
        std::cout << "  words (vocabulary): " << graph.vocabularySize() << "\n"
                  << "  word tokens       : " << graph.totalTokens() << "\n"
                  << "  edges             : " << graph.edgeCount() << "\n";
    } else if (cmd == ":depth") {
        if (arg.empty()) { std::cout << "  depth = " << opt.depth << "\n"; return; }
        opt.depth = std::max(1, std::atoi(arg.c_str()));
        std::cout << "  depth = " << opt.depth << "\n";
    } else if (cmd == ":top") {
        if (arg.empty()) { std::cout << "  top = " << opt.top << "\n"; return; }
        opt.top = static_cast<std::size_t>(std::max(1, std::atoi(arg.c_str())));
        std::cout << "  top = " << opt.top << "\n";
    } else if (cmd == ":gen") {
        runGenerate(predictor, arg, opt, graph);
    } else if (cmd == ":graph") {
        std::string w = text::cleanWord(arg);
        if (!graph.hasWord(w) && w != Graph::START) {
            std::cout << "  '" << w << "' is not in the dataset.\n";
            return;
        }
        printSuggestions(predictor.suggestNext(w, 15), "'" + w + "' is followed by:");
    } else {
        std::cout << "  unknown command, try :help\n";
    }
}

void handleText(const std::string& line, const Options& opt, const Predictor& predictor) {
    std::vector<std::string> tokens;
    for (const auto& s : text::splitSentences(line)) {
        tokens.insert(tokens.end(), s.begin(), s.end());
    }

    unsigned char last = static_cast<unsigned char>(line.back());
    bool halfTyped = !tokens.empty() && (std::isalpha(last) || last == '\'');

    if (halfTyped) {
        std::string prefix = tokens.back();
        std::string prev = tokens.size() >= 2 ? tokens[tokens.size() - 2] : "";
        printSuggestions(predictor.complete(prefix, prev, opt.top),
                         "completions for '" + prefix + "':");
    } else {
        std::string prev = tokens.empty() ? "" : tokens.back();
        printSuggestions(predictor.suggestNext(prev, opt.top),
                         prev.empty() ? "sentence starters:" : "after '" + prev + "':");
    }
}

}  // namespace

int main(int argc, char** argv) {
    Options opt;
    if (!parseArgs(argc, argv, opt)) {
        printUsage(argv[0]);
        return 1;
    }

    if (endsWith(opt.dataset, ".pdf")) {
        std::cerr << "'" << opt.dataset << "' is a PDF. Convert it to text first:\n"
                  << "  python3 tools/pdf_to_txt.py " << opt.dataset << "\n";
        return 1;
    }

    Graph graph;
    std::size_t sentences = 0;
    try {
        sentences = graph.loadFromFile(opt.dataset);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    if (graph.vocabularySize() == 0) {
        std::cerr << "Error: no words found in " << opt.dataset << "\n";
        return 1;
    }

    Predictor predictor(graph);
    std::cout << "Loaded " << opt.dataset << ": " << sentences << " sentences, "
              << graph.vocabularySize() << " unique words, " << graph.edgeCount()
              << " edges.\n";
    printHelp();

    bool running = true;
    std::string line;
    while (running) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        if (line.find_first_not_of(" \t\r\n") == std::string::npos) continue;
        if (line[0] == ':') {
            handleCommand(line, opt, graph, predictor, running);
        } else {
            while (!line.empty() && line.back() == '\r') line.pop_back();
            handleText(line, opt, predictor);
        }
    }
    std::cout << "\n";
    return 0;
}
