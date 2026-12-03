#!/usr/bin/env python3
"""S1 - LO-phonon emission rate in sapphire (bare electrons, 20 mK).

Reference (independent, written here from DECISIONS.md): multimode Fröhlich
emission rate per mode
    Gamma_s(E) = alpha_s omega_s (N_s + 1) F(E / hbar omega_s),
    F(u) = (2/sqrt(u)) ln(sqrt(u) + sqrt(u - 1)) for u > 1, else 0,
N_s = 0 at 20 mK; alpha_s = Heinz et al. x sqrt(0.25) (m = 0.25 m_e).
Total = sum (unit weights); direction-averaged: E||c modes x 1/3, E perp c
modes x 2/3.
Simulation: G4CMPLOPhononRate evaluated on a grid (data/S1_rates.csv), and
Monte Carlo points from fixed-energy electrons (data/S1_mc.csv): 1/<t> of the
first LO attempt (unit-weight total) and acceptance x that rate
(direction-averaged rate).
"""
import numpy as np
import matplotlib.pyplot as plt
import vstyle as vs

HBAR = 6.62607015e-34 / (2 * 3.141592653589793) / 1.602176634e-19   # eV s (SI 2019, exact)
MODES = [(0.0480, 0.017, False), (0.0597, 0.068, False), (0.0633, 0.140, True),
         (0.0781, 0.006, False), (0.1090, 1.025, True), (0.1120, 1.145, False)]
NAMES = ["48", "59.7", "63.3", "78.1", "109", "112"]


def F(u):
    u = np.asarray(u, float)
    out = np.zeros_like(u)
    ok = u > 1.0
    su = np.sqrt(u[ok])
    out[ok] = 2.0 * np.log(su + np.sqrt(u[ok] - 1.0)) / su
    return out


def mode_rate(i, E):                          # 1/ps
    hw, a, _ = MODES[i]
    return a * (hw / HBAR) * F(E / hw) * 1e-12


def total(E):
    return sum(mode_rate(i, E) for i in range(6))


def diravg(E):
    return sum(mode_rate(i, E) * (1 / 3 if MODES[i][2] else 2 / 3) for i in range(6))


g, meta = vs.read("S1_rates.csv")
mc, meta_mc = vs.read("S1_mc.csv")
E = g["E_eV"]

# Grid vs analytic
ratios = {"total": g["total_per_ps"] / np.where(total(E) > 0, total(E), np.nan),
          "diravg": g["diravg_per_ps"] / np.where(diravg(E) > 0, diravg(E), np.nan)}
worst = 0.0
for i, n in enumerate(NAMES):
    ref = mode_rate(i, E)
    ok = ref > 0
    r = g[f"r{n}_per_ps"][ok] / ref[ok]
    zero_ok = np.all(g[f"r{n}_per_ps"][~ok] == 0)
    worst = max(worst, np.abs(r - 1).max())
    print(f"  mode {n:>4s} meV: max |C++/analytic - 1| = {np.abs(r - 1).max():.2e},"
          f" zero below threshold: {zero_ok}")
for k, r in ratios.items():
    worst = max(worst, np.nanmax(np.abs(r - 1)))
    print(f"  {k:6s}: max |C++/analytic - 1| = {np.nanmax(np.abs(r - 1)):.2e}")
print(f"S1 ({vs.provenance(meta)}): grid max relative deviation {worst:.2e}")

# Monte Carlo points
Es = np.unique(mc["E_eV"])
pts = []
for e in Es:
    s = mc[mc["E_eV"] == e]
    n = len(s)
    rate = 1.0 / s["t_first_ps"].mean()
    srate = rate / np.sqrt(n)
    f = s["accepted"].mean()
    sf = np.sqrt(f * (1 - f) / n)
    acc = f * rate
    sacc = acc * np.sqrt((sf / f) ** 2 + (srate / rate) ** 2)
    pts.append((e, n, rate, srate, acc, sacc))
pts = np.array(pts)
z_tot = (pts[:, 2] - total(pts[:, 0])) / pts[:, 3]
z_avg = (pts[:, 4] - diravg(pts[:, 0])) / pts[:, 5]
print(f"S1 MC ({vs.provenance(meta_mc)}): {int(pts[0,1])} electrons per energy")
for row, zt, za in zip(pts, z_tot, z_avg):
    print(f"  E = {row[0]:5.2f} eV: 1/<t> = {row[2]:7.2f} +- {row[3]:5.2f} /ps"
          f" (ref {total(row[0]):7.2f}, z {zt:+.2f}); accepted"
          f" {row[4]:7.2f} +- {row[5]:5.2f} (ref {diravg(row[0]):7.2f}, z {za:+.2f})")
chi2 = np.sum(z_tot**2) + np.sum(z_avg**2)
ndf = 2 * len(pts)
print(f"  MC: chi2/ndf = {chi2:.1f}/{ndf}, max |z| = {max(np.abs(z_tot).max(), np.abs(z_avg).max()):.2f}")

# Figure
fig, ax, rx = vs.comparison(figsize=(9, 8))
fig.subplots_adjust(right=0.98)
Ef = np.geomspace(0.048, 10, 2000)
cols = [vs.SKY, vs.GREEN, vs.PURPLE, "#888888", vs.ORANGE, vs.BLUE]
sub = slice(None, None, 12)
for i, n in enumerate(NAMES):
    ax.plot(Ef, mode_rate(i, Ef), color=cols[i], lw=1.5,
            label=f"{n} meV ({'E$\\parallel$c' if MODES[i][2] else 'E$\\perp$c'})")
    ax.plot(E[sub], g[f"r{n}_per_ps"][sub], "o", ms=3, color=cols[i])
ax.plot(Ef, total(Ef), color=vs.REF, lw=2.5, label="total (unit weights)")
ax.plot(Ef, diravg(Ef), color=vs.REF, lw=2.5, ls="--", label="direction-averaged")
ax.plot(E[sub], g["total_per_ps"][sub], "o", ms=4, color=vs.SIM,
        label="G4CMPLOPhononRate")
ax.plot(E[sub], g["diravg_per_ps"][sub], "o", ms=4, color=vs.SIM, mfc="white")
ax.errorbar(pts[:, 0], pts[:, 2], yerr=pts[:, 3], fmt="s", ms=8, color=vs.SIM,
            mfc=vs.YELLOW, label=r"MC: 1/$\langle t_{1}\rangle$")
ax.errorbar(pts[:, 0], pts[:, 4], yerr=pts[:, 5], fmt="D", ms=7, color=vs.SIM,
            mfc=vs.SKY, label="MC: acceptance x rate")
ax.set_xscale("log"); ax.set_yscale("log")
ax.set_ylim(1e-1, 2e3)
ax.set_ylabel(r"emission rate (ps$^{-1}$)")
ax.set_title("LO emission rate: code = multimode Fröhlich formula", loc="left")
ax.legend(loc="upper left", bbox_to_anchor=(1.02, 1.0), fontsize=13)

rx.axhline(1, color=vs.REF, lw=1.5)
rx.plot(E[sub], ratios["total"][sub], "o", ms=4, color=vs.SIM)
rx.errorbar(pts[:, 0], pts[:, 2] / total(pts[:, 0]), yerr=pts[:, 3] / total(pts[:, 0]),
            fmt="s", ms=7, color=vs.SIM, mfc=vs.YELLOW)
rx.errorbar(pts[:, 0], pts[:, 4] / diravg(pts[:, 0]), yerr=pts[:, 5] / diravg(pts[:, 0]),
            fmt="D", ms=6, color=vs.SIM, mfc=vs.SKY)
rx.set_ylim(0.9, 1.1)
rx.set_ylabel("sim / ref")
rx.set_xlabel("electron kinetic energy (eV)")
vs.save(fig, "S1")
