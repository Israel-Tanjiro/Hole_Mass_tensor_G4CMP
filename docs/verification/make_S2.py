#!/usr/bin/env python3
"""S2 - acoustic (Luke, LA only) emission by electron polarons.

Reference: mean free path to the first emission lambda = v / Gamma with
    Gamma = (v_L / 3 l0_ep) (M - 1)^3 / M,  M = k / k_s = p / (gamma_s m* v_L),
zero below the threshold E_s = (gamma_s - 1) m* c^2 ~ 1/2 m* v_L^2 = 107 ueV
(constants m*, v_L, l0_ep from the CSV header, i.e. from the lattice).
Simulation: e-polarons from the crystal centre in random directions; path to
the first emission, or to the surface (censored).  Estimate of lambda with
censoring (exponential): lambda_hat = total path / number of emissions,
standard error lambda_hat / sqrt(number of emissions).
"""
import numpy as np
import matplotlib.pyplot as plt
import vstyle as vs

C = 299792458.0
d, meta = vs.read("S2.csv")
k = vs.constants(meta["S2"])
mc2, vL, l0 = k["m*c2_eV"], k["vL_m_s"], k["l0_ep_um"] * 1e-6
gs = 1.0 / np.sqrt(1.0 - (vL / C) ** 2)
Es = (gs - 1.0) * mc2                                   # eV


def lam(E_eV):
    E = np.asarray(E_eV, float)
    pc = np.sqrt(E * E + 2 * E * mc2)
    v = pc * C / (E + mc2)
    M = pc / (gs * mc2 * vL / C)
    G = np.where(M > 1, (vL / (3 * l0)) * (M - 1) ** 3 / M, 0.0)
    with np.errstate(divide="ignore"):
        return np.where(G > 0, v / G, np.inf)            # m


print(f"S2 ({vs.provenance(meta)}): m*c2 = {mc2:.1f} eV, vL = {vL:.0f} m/s,"
      f" l0_ep = {l0*1e6:.4f} um, threshold E_s = {Es*1e6:.2f} ueV")
rows = []
for E in np.unique(d["E_ueV"]):
    s = d[d["E_ueV"] == E]
    n_em = int(s["emitted"].sum())
    total = s["path_um"].sum() * 1e-6
    ref = lam(E * 1e-6)
    if n_em > 0:
        lh = total / n_em
        se = lh / np.sqrt(n_em)
        z = (lh - ref) / se
        rows.append((E, len(s), n_em, lh, se, ref, z))
        print(f"  E = {E:7.0f} ueV: {n_em:4d}/{len(s)} emitted, lambda = "
              f"{lh*1e6:10.4g} +- {se*1e6:8.3g} um, ref {ref*1e6:10.4g} um, z {z:+.2f}")
    else:
        rows.append((E, len(s), 0, np.nan, np.nan, ref, np.nan))
        print(f"  E = {E:7.0f} ueV: 0/{len(s)} emitted (below threshold:"
              f" {E*1e-6 < Es}), mean path to surface {s['path_um'].mean():.0f} um")
r = np.array(rows)
em = r[:, 2] > 0
z = r[em, 6]
print(f"  chi2/ndf = {np.sum(z**2):.1f}/{em.sum()}, max |z| = {np.abs(z).max():.2f};"
      f" emissions below threshold: {int(r[~em & (r[:,0]*1e-6 < Es), 2].sum())}")

fig, ax, rx = vs.comparison()
Ef = np.geomspace(Es * 1e6 * 1.0005, 1.2e4, 600)
ax.plot(Ef, lam(Ef * 1e-6) * 1e6, color=vs.REF, label=r"$\lambda = v/\Gamma$")
ax.errorbar(r[em, 0], r[em, 3] * 1e6, yerr=r[em, 4] * 1e6, fmt="o", ms=7,
            color=vs.SIM, label="Geant4: path to first emission")
ax.axvline(Es * 1e6, color=vs.BLUE, ls=":", lw=2)
ax.text(Es * 1e6 * 0.93, 3e1, r"$\frac{1}{2}m^*v_L^2$ = %.0f $\mu$eV" % (Es * 1e6),
        rotation=90, ha="right", va="bottom", color=vs.BLUE, fontsize=13)
below = r[~em, 0]
ax.plot(below, np.full(len(below), 4e3), "v", ms=11, color=vs.SIM, mfc="white",
        label="no emission (ballistic)")
ax.set_xscale("log"); ax.set_yscale("log")
ax.set_ylim(1, 1e4)
ax.set_ylabel(r"mean free path ($\mu$m)")
ax.set_title("Polaron Luke emission: free path follows v/Γ, none below threshold",
             loc="left", fontsize=15)
ax.legend(loc="upper right")
rx.axhline(1, color=vs.REF, lw=1.5)
rx.errorbar(r[em, 0], r[em, 3] / r[em, 5], yerr=r[em, 4] / r[em, 5], fmt="o",
            ms=7, color=vs.SIM)
rx.axvline(Es * 1e6, color=vs.BLUE, ls=":", lw=2)
rx.set_ylim(0.8, 1.2)
rx.set_ylabel("sim / ref")
rx.set_xlabel(r"polaron kinetic energy ($\mu$eV)")
vs.save(fig, "S2")
