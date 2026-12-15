#!/usr/bin/env python3
"""Convert a PDF into a plain-text training file for the autocomplete program.

Usage:
    python3 tools/pdf_to_txt.py book.pdf [output.txt] [--strip-gutenberg]

Uses `pdftotext` (poppler) if installed, otherwise falls back to the `pypdf`
package (pip install pypdf).  --strip-gutenberg removes the Project Gutenberg
licence header/footer so it doesn't pollute the word graph.
"""
import re
import shutil
import subprocess
import sys


def extract_with_pdftotext(path):
    result = subprocess.run(["pdftotext", path, "-"], capture_output=True, check=True)
    return result.stdout.decode("utf-8", errors="ignore")


def extract_with_pypdf(path):
    try:
        from pypdf import PdfReader
    except ImportError:
        sys.exit("Install poppler (pdftotext) or run: pip install pypdf")
    return "\n".join((page.extract_text() or "") for page in PdfReader(path).pages)


def strip_gutenberg(text):
    start = re.search(r"\*\*\* ?START OF.*?\*\*\*", text, re.I | re.S)
    if start:
        text = text[start.end():]
    end = re.search(r"\*\*\* ?END OF.*?\*\*\*", text, re.I | re.S)
    if end:
        text = text[: end.start()]
    return text


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    flags = {a for a in sys.argv[1:] if a.startswith("--")}
    if not args or "--help" in flags:
        print(__doc__)
        sys.exit(0 if "--help" in flags else 1)

    src = args[0]
    dst = args[1] if len(args) > 1 else re.sub(r"\.pdf$", "", src, flags=re.I) + ".txt"

    text = extract_with_pdftotext(src) if shutil.which("pdftotext") else extract_with_pypdf(src)
    text = text.replace("\x0c", "\n\n")  # form feed = page break
    if "--strip-gutenberg" in flags:
        text = strip_gutenberg(text)

    with open(dst, "w", encoding="utf-8") as f:
        f.write(text)
    print(f"Wrote {dst} ({len(text.split())} words)")


if __name__ == "__main__":
    main()
