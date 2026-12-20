"""Export a trained checkpoint to the int8 model.bin the firmware reads.
usage: python export.py out/stage2.pt firmware/data/model.bin
"""
import os, sys, torch
LLAMA = os.environ.get("LLAMA2C", "/home/user/llama2.c")
sys.path.insert(0, LLAMA)
from model import Transformer, ModelArgs
from export import version2_export

src, dst = sys.argv[1], sys.argv[2]
ck = torch.load(src) if os.path.exists(src) else None
cfg = dict(ck["cfg"]) if ck else dict(dim=160, n_layers=5, n_heads=5, n_kv_heads=5, vocab_size=1024,
                                      multiple_of=32, max_seq_len=128, dropout=0.0)
cfg["dropout"] = 0.0
m = Transformer(ModelArgs(**cfg))
if ck: m.load_state_dict(ck["model"])
m.eval()
version2_export(m, dst, group_size=64)
print(dst, os.path.getsize(dst), "bytes")
