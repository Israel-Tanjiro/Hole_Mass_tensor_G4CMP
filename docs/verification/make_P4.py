#!/usr/bin/env python3
"""P4 - energy conservation per event.

residual = (deposits incl. NIEL + phonons (E x w) + polaron/trapped energies
- E0) / E0, for the 9 eV electrons of P1 (LO cascade, conversion, polaron
absorbed at the surface) and for the 9 eV holes of P3 (E0 = 9 eV + E_ST).
Reference: 0.  Electrons sit at ~2.5e-11 relative: every bare-electron step
recomputes E from p with the upstream form sqrt(p^2+m^2) - m, which loses
~1e-12 relative per step (on the upstream report list, DECISIONS.md);
holes take no such steps.
"""
import numpy as np
import matplotlib.pyplot as plt
import vstyle as vs

d, m = vs.read("P4.csv")
print(f"P4 ({vs.provenance(m)})")
fig, axes = plt.subplots(1, 2, figsize=(15, 5.5), gridspec_kw={"wspace": 0.3})
for ax, part, name in zip(axes, ("e-", "h+"), ("electrons, 9 eV", "holes, 9 eV + E_ST")):
    r = d["residual"][d["particle"] == part]
    print(f"  {part}: {len(r)} events, residual mean {r.mean():+.2e}, max |residual|"
          f" {np.abs(r).max():.2e}")
    big = max(np.abs(r).max(), 1e-16)
    expo = int(np.floor(np.log10(big)))
    scale = 10.0 ** expo
    lim = big / scale * 1.3
    ax.hist(r / scale, bins=np.linspace(-lim, lim, 41), color=vs.SKY,
            edgecolor=vs.SIM, lw=0.8, label=f"Geant4 ({len(r)} events)")
    ax.axvline(0, color=vs.REF, lw=2, label="exact conservation")
    ax.set_xlabel(r"(out $-E_0$)/$E_0$  ($10^{%d}$)" % expo)
    ax.set_ylabel("events")
    ax.set_title(f"Energy balance per event: {name}", loc="left")
    ax.legend(loc="upper left")
vs.save(fig, "P4")
