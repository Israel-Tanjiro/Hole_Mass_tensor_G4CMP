#!/usr/bin/env python3
"""H1 - hole velocity direction vs crystal-momentum direction (hole mass
tensor m_perp = 6.3, m_par = 0.36 m_e, c = lattice z).

Reference: tan(theta_v) = (m_par/m_perp) tan(theta_P), with theta_P the
direction of the crystal momentum P_Q = hbar k (G4CMP's track momentum is the
kinetic momentum p, parallel to v by convention; P_Q = M p / m).
Data: data/H1.csv from tests/verifyPolaron H1.  Prints the agreement numbers
for LOG.md; writes figures/H1.png/.pdf.
"""
import numpy as np
import matplotlib.pyplot as plt
import vstyle as vs

M_PERP, M_PAR = 6.3, 0.36

d, meta = vs.read("H1.csv")
tP = np.radians(d["theta_PQ_deg"])
ref = np.degrees(np.arctan2(np.sin(tP) / M_PERP, np.cos(tP) / M_PAR))
res_map = d["theta_v_map_deg"] - ref
res_run = d["theta_v_run_deg"] - ref
ratio_v = d["v_run_m_s"] / d["v_map_m_s"]

print(f"H1 ({vs.provenance(meta)}): {len(d)} holes")
print(f"  map: max |theta_v - ref| = {np.abs(res_map).max():.3e} deg")
print(f"  run (first step): max |theta_v - ref| = {np.abs(res_run).max():.3e} deg")
print(f"  run speed / map speed: min {ratio_v.min():.4f}, max {ratio_v.max():.4f}"
      f" (1 = the run's speed follows the tensor)")
along = np.abs(np.cos(tP)) > 0.999
across = np.abs(np.cos(tP)) < 0.01
if along.any():
    print(f"  near c (|cos| > 0.999): v_run/v_map = {ratio_v[along].mean():.4f}")
if across.any():
    print(f"  near basal plane (|cos| < 0.01): v_run/v_map = {ratio_v[across].mean():.4f}")

order = np.argsort(d["theta_PQ_deg"])
fig, ax, rx = vs.comparison()
th = np.linspace(0, 180, 721)
ax.plot(th, np.degrees(np.arctan2(np.sin(np.radians(th)) / M_PERP,
                                  np.cos(np.radians(th)) / M_PAR)),
        color=vs.REF, label=r"$\tan\theta_v = (m_\parallel/m_\perp)\tan\theta_P$",
        zorder=1)
ax.plot(d["theta_PQ_deg"], d["theta_v_map_deg"], "o", ms=3, color=vs.SIM,
        label="lattice map (MapPtoV_hole)", zorder=2)
ax.plot(d["theta_PQ_deg"], d["theta_v_run_deg"], "x", ms=4, color=vs.ORANGE,
        label="Geant4 run, first step", zorder=3)
ax.set_ylabel(r"$\theta_v$ from c (deg)")
ax.set_xlim(0, 180); ax.set_ylim(-5, 185)
ax.legend(loc="upper left")
ax.set_title(r"Hole velocity hugs c: $m_\parallel = 0.36$, $m_\perp = 6.3$ $m_e$",
             loc="left")
rx.plot(d["theta_PQ_deg"][order], res_map[order] * 1e12, "o", ms=3,
        color=vs.SIM)
rx.axhline(0, color=vs.REF, lw=1.5)
rx.set_ylabel(r"map $-$ ref" "\n" r"($10^{-12}$ deg)")
rx.set_xlabel(r"$\theta_P$ (crystal momentum) from c (deg)")
rx.set_xticks(range(0, 181, 30))
vs.save(fig, "H1")
