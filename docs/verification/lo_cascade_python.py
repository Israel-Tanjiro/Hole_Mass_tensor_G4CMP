#!/usr/bin/env python3
"""Reference data for P1-P3: the independent Python Monte Carlo of the LO
cascade (docs/validation/lo_cascade_compare.py, written from DECISIONS.md,
not from the C++), run for N electrons at 9 eV from direction
(0.3, 0.4, 0.866), seed 20261202.

Usage: python3 lo_cascade_python.py OUT.csv [N]
Writes one row per electron: emissions per mode, LO attempts, time to
conversion (< 48 meV) and energy at conversion.
"""
import importlib.util
import sys
from pathlib import Path
import numpy as np

here = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location(
    "lo_cascade_compare", here.parent / "validation" / "lo_cascade_compare.py")
mc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mc)


def main():
    out = Path(sys.argv[1])
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 20000
    seed = 20261202
    rng = np.random.default_rng(seed)
    rows = []
    for i in range(n):
        counts, t, E, att = mc.cascade(rng)
        rows.append((i, *counts, att, t * 1e12, E * 1e3))
    out.parent.mkdir(parents=True, exist_ok=True)
    with open(out, "w") as f:
        f.write("# P_python: independent Python MC of the LO cascade "
                "(docs/validation/lo_cascade_compare.py), 9 eV e-, 20 mK\n")
        f.write("# commit n/a (Python reference)\n# geant4 none\n")
        f.write(f"# seed {seed}\n")
        f.write("event,n48,n59.7,n63.3,n78.1,n109,n112,n_attempts,"
                "t_conv_ps,E_conv_meV\n")
        for r in rows:
            f.write(",".join(str(x) for x in r[:8]) +
                    f",{r[8]:.10g},{r[9]:.10g}\n")
    print(f"wrote {out} ({n} electrons)")


if __name__ == "__main__":
    main()
