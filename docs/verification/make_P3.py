#!/usr/bin/env python3
"""P3 - conversion to polarons.

(a) Energy of the bare electron at conversion (below 48 meV), Geant4 vs the
    independent Python MC; ratio panel.
(b) Polaron energy E' vs bare energy E at conversion: momentum is kept, so
    E' = (m/m*) E with m = 0.25, m* = 0.30 (relativistic correction
    ~E/mc^2 < 1e-6); relative residual panel.
(c) Holes at creation (9 eV): phonon energy per hole vs E_kin + E_ST =
    9.77 eV and the number of phonons; residual panel.
"""
import numpy as np
import matplotlib.pyplot as plt
import vstyle as vs

p3, m3 = vs.read("P3.csv")
py, _ = vs.read("P_python.csv")
h, mh = vs.read("P3_holes.csv")
E, Ep = p3["E_conv_meV"], p3["E_polaron_meV"]
ratio = 0.25 / 0.30
rel = Ep / (ratio * E) - 1
Est = 0.77
Eh = h["E_phonons_eV"] + h["E_deposit_eV"]

zE = vs.zscore(E.mean(), E.std(ddof=1) / np.sqrt(len(E)),
               py["E_conv_meV"].mean(),
               py["E_conv_meV"].std(ddof=1) / np.sqrt(len(py)))
print(f"P3 ({vs.provenance(m3)})")
print(f"  energy at conversion: Geant4 {E.mean():.3f} meV, Python"
      f" {py['E_conv_meV'].mean():.3f} meV, z = {zE:+.2f}")
print(f"  E'/((m/m*) E) - 1: min {rel.min():.2e}, max {rel.max():.2e}")
print(f"  holes ({vs.provenance(mh)}): phonons per hole {h['n_phonons'].min()}-"
      f"{h['n_phonons'].max()} (mean {h['n_phonons'].mean():.1f}), energy"
      f" {Eh.mean():.12f} eV, max |E - 9.77| = {np.abs(Eh - (9.0 + Est)).max():.2e} eV;"
      f" hole polarons per hole {h['n_hpolaron'].mean():.0f} at rest"
      f" (max E {h['E_hpolaron_eV'].max():.1e} eV)")

fig = plt.figure(figsize=(21, 7))
gs = fig.add_gridspec(2, 3, height_ratios=(3, 1), hspace=0.06, wspace=0.42)

ax = fig.add_subplot(gs[0, 0]); rx = fig.add_subplot(gs[1, 0], sharex=ax)
bins = np.linspace(0, 48, 25); c = 0.5 * (bins[1:] + bins[:-1]); w = np.diff(bins)
hg, _ = np.histogram(E, bins); hp, _ = np.histogram(py["E_conv_meV"], bins)
dg, sg = hg / (len(E) * w), np.sqrt(hg) / (len(E) * w)
dp, sp = hp / (len(py) * w), np.sqrt(hp) / (len(py) * w)
ok = (hg > 0) & (hp > 0)
chi2 = np.sum((dg[ok] - dp[ok]) ** 2 / (sg[ok] ** 2 + sp[ok] ** 2))
print(f"  energy-at-conversion histogram: chi2/ndf = {chi2:.1f}/{ok.sum()}")
ax.stairs(dp, bins, color=vs.REF, lw=2, label="Python MC")
ax.errorbar(c, dg, yerr=sg, fmt="o", ms=5, color=vs.SIM, label="Geant4")
ax.set_ylabel(r"density (meV$^{-1}$)")
ax.set_title(f"Energy at conversion (mean {E.mean():.1f} meV)", loc="left")
ax.legend(loc="upper left")
plt.setp(ax.get_xticklabels(), visible=False)
rx.axhline(1, color=vs.REF, lw=1.5)
rr = np.where(ok, dg / np.where(dp > 0, dp, 1), np.nan)
rx.errorbar(c, rr, yerr=np.where(ok, rr * np.hypot(sg / np.where(dg > 0, dg, 1),
                                                   sp / np.where(dp > 0, dp, 1)), np.nan),
            fmt="o", ms=5, color=vs.SIM)
rx.set_ylim(0, 2); rx.set_ylabel("Geant4 /\nPython")
rx.set_xlabel("bare energy at conversion (meV)")

ax = fig.add_subplot(gs[0, 1]); rx = fig.add_subplot(gs[1, 1], sharex=ax)
xx = np.linspace(0, 48, 2)
ax.plot(xx, ratio * xx, color=vs.REF, label=r"$E' = (m/m^*)\,E$")
ax.plot(E, Ep, "o", ms=3, color=vs.SIM, label="Geant4")
ax.set_ylabel(r"polaron energy $E'$ (meV)")
ax.set_title("Momentum kept at conversion", loc="left")
ax.legend(loc="upper left")
plt.setp(ax.get_xticklabels(), visible=False)
rx.axhline(0, color=vs.REF, lw=1.5)
rx.plot(E, rel * 1e6, "o", ms=3, color=vs.SIM)
rx.set_ylabel(r"rel. diff." "\n" r"($10^{-6}$)")
rx.set_xlabel(r"bare energy $E$ (meV)")

ax = fig.add_subplot(gs[0, 2]); rx = fig.add_subplot(gs[1, 2], sharex=ax)
ev = h["event"]
ax.axhline(9.0 + Est, color=vs.REF, lw=2, label=r"$E_{\rm kin} + E_{\rm ST}$ = 9.77 eV")
ax.plot(ev, Eh, "o", ms=2, color=vs.SIM,
        label=f"Geant4: {int(h['n_phonons'].mean())} phonons per hole")
ax.set_ylim(9.6, 9.9)
ax.set_ylabel("phonon energy per hole (eV)")
ax.set_title("Holes self-trap at creation", loc="left")
ax.legend(loc="lower left")
plt.setp(ax.get_xticklabels(), visible=False)
rx.axhline(0, color=vs.REF, lw=1.5)
rx.plot(ev, (Eh - (9.0 + Est)) * 1e12, "o", ms=2, color=vs.SIM)
rx.set_ylabel(r"diff." "\n" r"($10^{-12}$ eV)")
rx.set_xlabel("hole (event)")
vs.save(fig, "P3")
