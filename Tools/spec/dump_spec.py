"""Dump the data of refsim as JSON. Computes nothing and never changes refsim.

Usage: python3 -I Tools/spec/dump_spec.py Spec/ref/sjezd_refsim.py
"""
import importlib.util
import json
import sys

sys.dont_write_bytecode = True
spec = importlib.util.spec_from_file_location("refsim", sys.argv[1])
ref = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ref)

json.dump({
    "const": {k: getattr(ref, k) for k in ("G", "RHO", "DT", "DS")},
    "ski": {"recipe": ref.SKI_RECIPE, "defaults": ref.SKI_DEFAULTS, "finish": ref.SKI_FINISH,
            "gates": ref.SKI_GATES, "params": ref.SKI},
    "ice": {"recipe": ref.ICE_RECIPE, "defaults": ref.ICE_DEFAULTS, "finish": ref.ICE_FINISH,
            "clock": ref.ICE_CLOCK, "params": ref.ICE},
    "sleds": ref.SLEDS,
}, sys.stdout, indent=1, ensure_ascii=False)
print()
