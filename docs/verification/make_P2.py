#!/usr/bin/env python3
"""P2 - LO phonons emitted per electron, per mode (9 eV e- to 48 meV).

Geant4 (2000 e-, data/P2.csv) vs the independent Python MC (20000 e-,
data/P_python.csv); ratio panel.  Also the total and the acceptance
(accepted / attempted emissions, thinning by the mode polarisation).
"""
import numpy as np
import matplotlib.pyplot as plt
import vstyle as vs

g, mg = vs.read("P2.csv")
py, mpy = vs.read("P_python.csv")
modes = ["48", "59.7", "63.3", "78.1", "109", "112"]
pol = ["⊥", "⊥", "∥", "⊥", "∥", "⊥"]

def stat(a):
    return a.mean(), a.std(ddof=1) / np.sqrt(len(a))

rows = []
for mo in modes:
    a, sa = stat(g[f"n{mo}"]); b, sb = stat(py[f"n{mo}"])
    rows.append((a, sa, b, sb, vs.zscore(a, sa, b, sb)))
tg = sum(g[f"n{m}"] for m in modes); tp = sum(py[f"n{m}"] for m in modes)
a, sa = stat(tg); b, sb = stat(tp)
rows.append((a, sa, b, sb, vs.zscore(a, sa, b, sb)))
R = np.array(rows)
acc_g = tg.sum() / g["n_attempts"].sum(); acc_p = tp.sum() / py["n_attempts"].sum()

print(f"P2 ({vs.provenance(mg)}): {len(g)} Geant4 e-, {len(py)} Python e-")
for name, r in zip(modes + ["total"], R):
    print(f"  {name:>5s}: Geant4 {r[0]:8.4f} +- {r[1]:.4f}, Python {r[2]:8.4f} +- {r[3]:.4f},"
          f" z {r[4]:+.2f}")
print(f"  chi2/ndf (6 modes) = {np.sum(R[:6,4]**2):.1f}/6, max |z| = {np.abs(R[:,4]).max():.2f};"
      f" acceptance Geant4 {acc_g:.4f}, Python {acc_p:.4f}")

fig, ax, rx = vs.comparison(figsize=(10, 7))
x = np.arange(len(modes))
for i, r in enumerate(R[:6]):
    ax.plot([i - 0.32, i + 0.32], [r[2], r[2]], color=vs.REF, lw=3,
            label="Python MC" if i == 0 else None)
ax.errorbar(x, R[:6, 0], yerr=R[:6, 1], fmt="o", ms=8, color=vs.SIM,
            label="Geant4")
ax.set_yscale("log")
ax.set_ylim(0.03, 100)
ax.set_ylabel("emissions per electron")
ax.set_title(f"LO phonons per mode, 9 eV → 48 meV (total {R[6,0]:.1f} per e$^-$)",
             loc="left")
ax.legend(loc="upper left")
rx.axhline(1, color=vs.REF, lw=1.5)
rx.errorbar(x, R[:6, 0] / R[:6, 2],
            yerr=(R[:6, 0] / R[:6, 2]) * np.sqrt((R[:6, 1] / R[:6, 0]) ** 2 +
                                                 (R[:6, 3] / R[:6, 2]) ** 2),
            fmt="o", ms=7, color=vs.SIM)
rx.set_ylim(0.7, 1.3)
rx.set_ylabel("Geant4 /\nPython")
rx.set_xticks(x)
rx.set_xticklabels([f"{m}\nE{p}c" for m, p in zip(modes, pol)])
rx.set_xlabel("LO mode (meV)")
vs.save(fig, "P2")
