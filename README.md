# WordGraph Autocomplete

A small C++17 autocomplete / next-word suggestion engine built on a **word-transition graph**.
It reads a plain-text corpus, learns which words follow which, and then:

- suggests the most likely **next words** (`the detective ` → `asked`, `received`, ...)
- **completes half-typed words** (`the detective sp` → `spoke`), ranking words that follow the previous word first
- **generates sentences** with two strategies: *local greedy* and *global greedy* (look-ahead)

## How it works

Every word is a node. A directed edge `a → b` stores how many times `b` directly followed `a`.
Each sentence is wrapped in virtual `<START>` and `<END>` nodes, so the graph also knows how
sentences begin and end.

```
<START> ─3→ the ─2→ cat ─1→ sat ─2→ <END>
                └1→ dog ─1→ sat
```

| Part | Idea | Complexity |
|------|------|------------|
| Training (`addEdge`) | `unordered_map<word, unordered_map<word, count>>` | O(1) average per word pair, O(N) total |
| Top-k suggestions | partial sort of the followers of one word | O(K log k) for K followers |
| Prefix completion | scan of the vocabulary (V words) | O(V) |
| Local greedy | pick the follower with the highest count | O(K) |
| Global greedy | recursively score paths up to depth *d* (best product of probabilities), memoised on (word, depth) | O(V·K) per call worst case instead of O(K^d) |

**Local vs global greedy.** Local greedy always takes the most frequent next word, even if the
sentence then runs into a dead end. Global greedy looks `d` words ahead and picks the next word
whose best continuation is most probable overall. The unit tests contain a small corpus where the two disagree.

## Project layout

```
include/      TextUtils.h  Graph.h  Predictor.h
src/          TextUtils.cpp  Graph.cpp  Predictor.cpp  main.cpp
tests/        test_basic.cpp           (no external framework)
tools/        pdf_to_txt.py            (PDF -> plain text)
data/         sample_corpus.txt / .pdf (small demo corpus)
Makefile  CMakeLists.txt
```

## Build & run

Requires a C++17 compiler (g++ / clang++).

```bash
make              # builds build/autocomplete
make test         # runs the unit tests
./build/autocomplete                       # uses data/sample_corpus.txt
./build/autocomplete path/to/corpus.txt --depth 4 --top 8
```

With CMake instead:

```bash
cmake -S . -B build && cmake --build build
./build/autocomplete data/sample_corpus.txt
```

### Interactive session

```
> the detective 
  after 'detective':
   1. asked      2x  9.5%
   2. received   2x  9.5%
> the detective sp
  completions for 'sp':
   1. spoke      1x
> :gen the
  local  greedy      : the detective
  global greedy (d=3): the door
```

Commands: `:gen [word]`, `:graph <word>`, `:depth N`, `:top K`, `:stats`, `:help`, `:quit`.
Note the **trailing space**: `the detective ` predicts the next word, `the detective sp` completes the current one.

## Using your own text or a PDF

The program reads **plain text**. For a PDF (a novel, paper, notes...), convert it first:

```bash
python3 tools/pdf_to_txt.py mybook.pdf mybook.txt
./build/autocomplete mybook.txt
```

The converter uses `pdftotext` if installed, otherwise `pip install pypdf`.
For Project Gutenberg books add `--strip-gutenberg` to drop the licence header and footer.
Any `.txt` ebook works directly, e.g. a Gutenberg "Plain Text UTF-8" download.

### Text handling

The tokenizer is built to cope with messy real-world text:

- sentences are split on `. ! ?`, not on line breaks, so hard-wrapped PDFs and books work
- abbreviations (`Mr.`, `Dr.`, `St.`) and decimals don't end a sentence; blank lines (headings) do
- words split by a hyphen at the end of a line (`inves-` / `tigation`) are re-joined
- punctuation, digits and quotes are dropped; apostrophes inside words are kept (`don't`, curly `’` too)
- everything is lowercased; only ASCII letters are kept (accented letters act as separators)

## Ideas for extension

- trie for faster prefix lookup on large vocabularies
- bigram + trigram context (two-word history instead of one)
- beam search instead of greedy generation
- save / load the trained graph so large corpora don't need re-training

## License

MIT
