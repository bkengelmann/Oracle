"""Clean public-domain gothic texts into one training file.

Input: one folder per book (GITenberg clones of Project Gutenberg texts).
Output: data/prose.txt, one paragraph per line, plain ASCII.
"""
import glob, os, re, sys, unicodedata

SRC = sys.argv[1] if len(sys.argv) > 1 else "/home/user/gut"
OUT = sys.argv[2] if len(sys.argv) > 2 else "/home/user/oracle/data/prose.txt"

# Words that must never reach a spectator's receipt. Paragraphs containing
# any of these are dropped from training entirely. (Old texts carry slurs.)
BLOCK = re.compile(r"\b(nigg\w*|negro\w*|darkey|darkie\w*|darky|coon|kaffir|wop|chink\w*|jap|japs|"
                   r"injun\w*|squaw|savages?|half-breed|mulatto|octoroon|quadroon|gypsy|gipsy|gypsies|"
                   r"jew|jews|jewess|hebrew|dago|spic|yid|sambo|pickaninn\w*|coolie\w*|massa|"
                   r"rape\w*|ravish\w*|harlot|whore\w*|suicide|self-murder)\b", re.I)

def read(path):
    raw = open(path, "rb").read()
    for enc in ("utf-8", "latin-1"):
        try:
            return raw.decode(enc)
        except UnicodeDecodeError:
            pass

def strip_gutenberg(t):
    s = re.search(r"\*\*\*\s*START OF (THE|THIS) PROJECT GUTENBERG[^\n]*\n", t)
    if s: t = t[s.end():]
    e = re.search(r"\*\*\*\s*END OF (THE|THIS) PROJECT GUTENBERG", t)
    if e: t = t[:e.start()]
    e = re.search(r"\n\s*End of (the )?Project Gutenberg", t, re.I)
    if e: t = t[:e.start()]
    return t

def to_ascii(t):
    t = t.replace("\u2018", "'").replace("\u2019", "'").replace("\u201c", '"').replace("\u201d", '"')
    t = t.replace("\u2014", " -- ").replace("\u2013", "-").replace("\u2026", "...")
    t = t.replace("_", "")  # Gutenberg italics markers
    t = unicodedata.normalize("NFKD", t)
    return t.encode("ascii", "ignore").decode()

def good_para(p):
    if len(p) < 60: return False                    # headings, chapter numbers
    letters = sum(c.isalpha() for c in p)
    if letters / len(p) < 0.7: return False         # tables, indexes
    up = sum(c.isupper() for c in p)
    if up / max(letters, 1) > 0.3: return False     # ALL CAPS headers
    if re.search(r"gutenberg|copyright|transcriber|footnote|illustration|\bISBN\b|www\.|http", p, re.I): return False
    if BLOCK.search(p): return False
    return True

def main():
    books = sorted(d for d in glob.glob(os.path.join(SRC, "*")) if os.path.isdir(d))
    out, total = [], 0
    for d in books:
        txts = glob.glob(os.path.join(d, "*.txt"))
        pick = [f for f in txts if f.endswith("-0.txt")] or [f for f in txts if not f.endswith("-8.txt")] or txts
        t = to_ascii(strip_gutenberg(read(pick[0]).replace("\r\n", "\n")))
        t = re.sub(r"\[[^\]]{0,200}\]", "", t)          # [1], [Illustration] etc.
        paras = [re.sub(r"\s+", " ", p).strip() for p in re.split(r"\n\s*\n", t)]
        kept = [p for p in paras if good_para(p)]
        out += kept
        n = sum(map(len, kept)); total += n
        print(f"{n/1e3:8.0f} KB  {os.path.basename(d)[:70]}")
    with open(OUT, "w") as f:
        f.write("\n".join(out) + "\n")
    print(f"total {total/1e6:.2f} MB, {len(out)} paragraphs -> {OUT}")

if __name__ == "__main__":
    main()
