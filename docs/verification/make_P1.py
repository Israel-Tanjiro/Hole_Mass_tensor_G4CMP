#!/usr/bin/env python3
"""P1 - LO-phonon cascade of 9 eV bare electrons to the polaron threshold.

Left: E(t) for 10 example electrons (Geant4), a staircase of LO emissions
down to 48 meV, where the electron converts to a polaron.
Right: time to conversion, Geant4 (2000 e-, data/P3.csv) vs the
independent Python MC (20000 e-, data/P_python.csv); ratio panel.
"""
import numpy as np
import matplotlib.pyplot as plt
import vstyle as vs

p1, m1 = vs.read("P1.csv")
p3, m3 = vs.read("P3.csv")
py, mpy = vs.read("P_python.csv")
tg, tp = p3["t_conv_ps"], py["t_conv_ps"]

print(f"P1 ({vs.provenance(m1)}): {len(p3)} Geant4 e-, {len(py)} Python e-")
for q in (50, 90, 99):
    print(f"  time to conversion p{q}: Geant4 {np.percentile(tg, q):.3f} ps,"
          f" Python {np.percentile(tp, q):.3f} ps")
# Two-sample Kolmogorov-Smirnov (the mean is dominated by a heavy tail of
# electrons waiting just above the 48 meV threshold, so it is not quoted)
allt = np.sort(np.concatenate([tg, tp]))
D = np.abs(np.searchsorted(np.sort(tg), allt, side="right") / len(tg)
           - np.searchsorted(np.sort(tp), allt, side="right") / len(tp)).max()
ne = len(tg) * len(tp) / (len(tg) + len(tp))
lam_ks = (np.sqrt(ne) + 0.12 + 0.11 / np.sqrt(ne)) * D
pks = 2 * sum((-1) ** (j - 1) * np.exp(-2 * j * j * lam_ks * lam_ks) for j in range(1, 101))
print(f"  KS: D = {D:.4f}, p = {min(max(pks, 0), 1):.3f}")
for T in (5, 20):
    fa, fb = (tg > T).mean(), (tp > T).mean()
    se = np.sqrt(fa * (1 - fa) / len(tg) + fb * (1 - fb) / len(tp))
    print(f"  P(t > {T} ps): Geant4 {fa:.4f}, Python {fb:.4f}, z = {(fa - fb) / se:+.2f}")

bins = np.geomspace(0.1, 30, 31)
hg, _ = np.histogram(tg, bins); hp, _ = np.histogram(tp, bins)
w = np.diff(bins)
dg, sg = hg / (len(tg) * w), np.sqrt(hg) / (len(tg) * w)
dp, sp = hp / (len(tp) * w), np.sqrt(hp) / (len(tp) * w)
ok = (hg > 0) & (hp > 0)
chi2 = np.sum((dg[ok] - dp[ok]) ** 2 / (sg[ok] ** 2 + sp[ok] ** 2))
print(f"  histogram: chi2/ndf = {chi2:.1f}/{ok.sum()}")

fig = plt.figure(figsize=(16, 7))
gs = fig.add_gridspec(2, 2, height_ratios=(3, 1), hspace=0.06, wspace=0.28)
ax = fig.add_subplot(gs[:, 0])
cols = plt.cm.viridis(np.linspace(0, 0.9, 10))
for ev in range(10):
    s = p1[p1["event"] == ev]
    t = np.concatenate([[0.0], s["t_ps"]])
    E = np.concatenate([[9000.0], s["E_after_meV"]])
    ax.step(t, E, where="post", color=cols[ev], lw=1.5)
    tc = p3["t_conv_ps"][ev]
    ax.plot([t[-1], tc], [E[-1], E[-1]], color=cols[ev], lw=1.5)
    ax.plot(tc, E[-1], "o", ms=5, color=cols[ev])
ax.axhline(48, color=vs.REF, ls="--", lw=2)
ax.text(1.9, 52, "48 meV: conversion to polaron", ha="right", va="bottom",
        color=vs.REF, fontsize=13)
ax.set_yscale("log")
ax.set_xlim(0, 2.0); ax.set_ylim(10, 2e4)
ax.set_xlabel("time (ps)"); ax.set_ylabel("electron kinetic energy (meV)")
ax.set_title("LO cascade: 10 electrons from 9 eV", loc="left")

ax2 = fig.add_subplot(gs[0, 1]); rx = fig.add_subplot(gs[1, 1], sharex=ax2)
ax2.stairs(dp, bins, color=vs.REF, lw=2, label=f"Python MC ({len(tp)} e$^-$)")
c = np.sqrt(bins[:-1] * bins[1:])
ax2.errorbar(c, dg, yerr=sg, fmt="o", ms=5, color=vs.SIM,
             label=f"Geant4 ({len(tg)} e$^-$)")
ax2.axvline(np.median(tg), color=vs.SIM, ls=":", lw=1.5)
ax2.text(np.median(tg) * 1.08, dg.max() * 0.9,
         f"median {np.median(tg):.2f} ps", fontsize=13)
ax2.set_xscale("log"); ax2.set_yscale("log")
ax2.set_ylabel(r"probability density (ps$^{-1}$)")
ax2.set_title("Time to conversion", loc="left")
ax2.legend(loc="lower left")
plt.setp(ax2.get_xticklabels(), visible=False)
r = np.where(ok, dg / np.where(dp > 0, dp, 1), np.nan)
sr = np.where(ok, r * np.sqrt((sg / np.where(dg > 0, dg, 1)) ** 2 +
                              (sp / np.where(dp > 0, dp, 1)) ** 2), np.nan)
rx.axhline(1, color=vs.REF, lw=1.5)
rx.errorbar(c, r, yerr=sr, fmt="o", ms=5, color=vs.SIM)
rx.set_ylim(0, 2)
rx.set_ylabel("Geant4 /\nPython")
rx.set_xlabel("time to conversion (ps)")
vs.save(fig, "P1")
