"""Train the pocket oracle's tiny Llama-style model from scratch (CPU).

Stages:
  tok    - train a 1024-piece BPE tokenizer and export tokenizer.bin
  data   - encode prose + prophecies into uint16 token streams
  train  - stage 1: gothic prose + prophecies; stage 2: prophecies only
Model code: llama2.c's model.py (MIT, Andrej Karpathy), imported unchanged.
"""
import math, os, random, sys, time
import numpy as np
import torch

LLAMA = os.environ.get("LLAMA2C", "/home/user/llama2.c")
sys.path.insert(0, LLAMA)
from model import Transformer, ModelArgs  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D = os.path.join(ROOT, "data")
OUT = os.path.join(ROOT, "out")
os.makedirs(OUT, exist_ok=True)

VOCAB = 1024
CFG = dict(dim=160, n_layers=5, n_heads=5, n_kv_heads=5, vocab_size=VOCAB,
           multiple_of=32, max_seq_len=128, dropout=0.1)
HAND_WEIGHT = 3   # hand-written lines count this many times


def hand_lines():
    sys.path.insert(0, os.path.join(ROOT, "scripts"))
    import prophecies
    return [l.strip() for l in prophecies.HAND.strip().splitlines() if l.strip()]


def tok():
    import sentencepiece as spm
    prose = open(os.path.join(D, "prose.txt")).read()
    proph = open(os.path.join(D, "prophecies.txt")).read()
    with open(os.path.join(D, "tok_train.txt"), "w") as f:
        f.write(prose + (proph * 3) + ("\n".join(hand_lines()) + "\n") * 10)
    spm.SentencePieceTrainer.train(
        input=os.path.join(D, "tok_train.txt"), model_prefix=os.path.join(OUT, "tok1024"),
        model_type="bpe", vocab_size=VOCAB, self_test_sample_size=0, input_format="text",
        character_coverage=1.0, num_threads=4, split_digits=True, allow_whitespace_only_pieces=True,
        byte_fallback=True, unk_surface=r" \342\201\207 ", normalization_rule_name="identity",
        max_sentence_length=20000, input_sentence_size=2000000, shuffle_input_sentence=True)
    from tokenizer import Tokenizer  # llama2.c exporter
    Tokenizer(os.path.join(OUT, "tok1024.model")).export()   # writes tok1024.bin
    print("tokenizer done")


def data():
    import sentencepiece as spm
    sp = spm.SentencePieceProcessor(model_file=os.path.join(OUT, "tok1024.model"))
    bos, eos = sp.bos_id(), sp.eos_id()
    prose = [l for l in open(os.path.join(D, "prose.txt")).read().splitlines() if l]
    ids = sp.encode(prose)
    stream = np.concatenate([np.array([bos] + x, dtype=np.uint16) for x in ids])
    stream.tofile(os.path.join(D, "prose.bin"))
    proph = [l for l in open(os.path.join(D, "prophecies.txt")).read().splitlines() if l]
    hand = set(hand_lines())
    # hold out 4% of lines for validation and novelty checks
    rnd = random.Random(7); rnd.shuffle(proph)
    nval = len(proph) // 25
    val, train = proph[:nval], proph[nval:]
    open(os.path.join(D, "proph_val.txt"), "w").write("\n".join(val) + "\n")
    lines = []
    for l in train:
        lines += [l] * (HAND_WEIGHT if l in hand else 1)
    for name, ls in (("proph_train", lines), ("proph_val", val)):
        enc = sp.encode(ls)
        arr = np.concatenate([np.array([bos] + x + [eos], dtype=np.uint16) for x in enc])
        arr.tofile(os.path.join(D, name + ".bin"))
        print(name, len(ls), "lines", len(arr), "tokens")
    print("prose tokens", len(stream), f"({sum(map(len, prose))/len(stream):.2f} chars/token)")


class Lines:
    """Batches of whole prophecy lines, each starting at BOS, padded."""
    def __init__(self, path, seq):
        a = np.fromfile(path, dtype=np.uint16).astype(np.int64)
        starts = np.where(a == 1)[0].tolist() + [len(a)]
        self.lines = [a[s:e] for s, e in zip(starts[:-1], starts[1:])]
        self.seq = seq

    def batch(self, bs):
        x = torch.zeros(bs, self.seq, dtype=torch.long)
        y = torch.full((bs, self.seq), -1, dtype=torch.long)
        for i in range(bs):
            buf = []
            while len(buf) < self.seq + 1:   # pack several lines per row
                buf += self.lines[random.randrange(len(self.lines))].tolist()
            buf = torch.tensor(buf[:self.seq + 1])
            x[i], y[i] = buf[:-1], buf[1:]
        return x, y


class Stream:
    def __init__(self, path, seq):
        self.a = np.fromfile(path, dtype=np.uint16).astype(np.int64)
        self.seq = seq

    def batch(self, bs):
        ix = np.random.randint(0, len(self.a) - self.seq - 1, bs)
        x = torch.from_numpy(np.stack([self.a[i:i + self.seq] for i in ix]))
        y = torch.from_numpy(np.stack([self.a[i + 1:i + 1 + self.seq] for i in ix]))
        return x, y


def loss_of(model, x, y):
    model(x, y)
    return model.last_loss


@torch.no_grad()
def evaluate(model, src, n=10, bs=32):
    model.eval()
    l = sum(loss_of(model, *src.batch(bs)).item() for _ in range(n)) / n
    model.train()
    return l


def run(stage, iters, lr, warm=100, bs=48, init=None, mix=0.0):
    torch.manual_seed(1337 + stage); random.seed(stage); np.random.seed(stage)
    seq = CFG["max_seq_len"]
    prose = Stream(os.path.join(D, "prose.bin"), seq)
    ptrain = Lines(os.path.join(D, "proph_train.bin"), seq)
    pval = Lines(os.path.join(D, "proph_val.bin"), seq)
    model = Transformer(ModelArgs(**CFG))
    if init:
        model.load_state_dict(torch.load(init)["model"])
    nparams = sum(p.numel() for p in model.parameters())
    print(f"stage {stage}: {nparams/1e6:.2f}M params, {iters} iters, lr {lr}")
    opt = model.configure_optimizers(0.1, lr, (0.9, 0.95), "cpu")
    t0 = time.time()
    for it in range(iters + 1):
        cur = lr * min(1, (it + 1) / warm) * (0.1 + 0.9 * 0.5 * (1 + math.cos(math.pi * it / iters)))
        for g in opt.param_groups: g["lr"] = cur
        if it % 250 == 0 or it == iters:
            msg = f"it {it} prophecy-val {evaluate(model, pval):.3f}"
            if stage == 1: msg += f" prose {evaluate(model, prose, 5):.3f}"
            print(msg, f"{time.time()-t0:.0f}s", flush=True)
        if it == iters: break
        # stage 1: mostly prose with some prophecy rows; stage 2: mostly prophecies
        nb = int(bs * mix)
        xs, ys = [], []
        if nb: xb, yb = ptrain.batch(nb); xs.append(xb); ys.append(yb)
        if bs - nb: xb, yb = prose.batch(bs - nb); xs.append(xb); ys.append(yb)
        x, y = torch.cat(xs), torch.cat(ys)
        loss = loss_of(model, x, y)
        opt.zero_grad(set_to_none=True)
        loss.backward()
        torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
        opt.step()
        if it % 50 == 0:
            print(f"  {it} loss {loss.item():.3f}", flush=True)
    path = os.path.join(OUT, f"stage{stage}.pt")
    torch.save({"model": model.state_dict(), "cfg": CFG}, path)
    print("saved", path)


if __name__ == "__main__":
    torch.set_num_threads(4)
    cmd = sys.argv[1]
    if cmd == "tok": tok()
    elif cmd == "data": data()
    elif cmd == "stage1": run(1, int(sys.argv[2]), 2e-3, mix=0.2)
    elif cmd == "stage2": run(2, int(sys.argv[2]), 5e-4, warm=50, init=os.path.join(OUT, "stage1.pt"), mix=float(sys.argv[3]) if len(sys.argv) > 3 else 0.6)
