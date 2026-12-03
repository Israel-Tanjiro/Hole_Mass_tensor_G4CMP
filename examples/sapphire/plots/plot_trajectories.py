#!/usr/bin/env python3
"""Trajectories of charge carriers and polarons, one figure per run tag.

Usage: python3 plots/plot_trajectories.py [prefix]   (default: traj)
Reads <prefix>_steps.csv (and _tracks.csv for the summary); writes
figures/<prefix>_<tag>.png/.pdf: projections x-z and y-z of every recorded
carrier/polaron path (step points as kept by /sapphire/output/stepStride;
interactions and track ends are always kept), electrodes at z = +-t/2.
Prints, per tag and particle, the fates and median times.
"""
import numpy as np
import matplotlib.pyplot as plt
import sstyle as ss

prefix = ss.prefix_arg("traj")
st, meta = ss.read(f"{prefix}_steps.csv")
tr, _ = ss.read(f"{prefix}_tracks.csv")
cfg = ss.config(meta)
t_um = float(cfg.get("thickness_mm", 0.5)) * 1e3
w_um = float(cfg.get("width_mm", 10)) * 1e3
print(f"{prefix}: {ss.provenance(meta)}; slab {w_um/1e3:g} x {w_um/1e3:g} x "
      f"{t_um/1e3:g} mm, c axis {cfg.get('cAxis')}")

tags = list(dict.fromkeys(st["tag"]))
for tag in tags:
    s = st[st["tag"] == tag]
    t = tr[tr["tag"] == tag]
    E = (t["Ex_Vcm"][0], t["Ey_Vcm"][0], t["Ez_Vcm"][0]) if len(t) else (0, 0, 0)
    print(f"\n[{tag}] field ({E[0]:g}, {E[1]:g}, {E[2]:g}) V/cm")
    for p in dict.fromkeys(t["particle"]):
        q = t[t["particle"] == p]
        fates, counts = np.unique(q["fate"], return_counts=True)
        dt = q["t1_ns"] - q["t0_ns"]
        print(f"  {p:26s} n {len(q):4d}  fates " +
              ", ".join(f"{f} {c}" for f, c in zip(fates, counts)) +
              f"; median lifetime {np.median(dt):.4g} ns, median path "
              f"{np.median(q['path_um']):.4g} um, median Luke phonons "
              f"{np.median(q['nLuke']):g}, LO phonons {np.median(q['nLO']):g}")

    fig, axs = plt.subplots(1, 2, figsize=(15, 6.2), gridspec_kw={"wspace": 0.25})
    seen = set()
    for (ev, trk), _ in sorted({(e, k): 0 for e, k in zip(s["event"], s["track"])}.items()):
        m = (s["event"] == ev) & (s["track"] == trk)
        p = s["particle"][m][0]
        lab = ss.PLAB[p] if p not in seen else None
        seen.add(p)
        for ax, h in zip(axs, ("x_um", "y_um")):
            ax.plot(s[h][m], s["z_um"][m], "-", lw=1.2, color=ss.PCOL[p],
                    alpha=0.8, label=lab)
            ax.plot(s[h][m][-1:], s["z_um"][m][-1:], "o", ms=4, color=ss.PCOL[p])
    for ax, h in zip(axs, ("x", "y")):
        for z in (t_um / 2, -t_um / 2):
            ax.axhline(z, color="0.5", lw=3, alpha=0.5)
        ax.set_xlabel(rf"${h}$ ($\mu$m)")
        ax.set_ylabel(r"$z$ ($\mu$m)")
        ax.set_ylim(-t_um / 2 * 1.08, t_um / 2 * 1.08)
    axs[0].plot([], [], color="0.5", lw=3, alpha=0.5, label="electrodes")
    axs[0].legend(loc="upper left", bbox_to_anchor=(0, 1.13), ncol=3)
    fig.suptitle(f"{tag}:  E = ({E[0]:g}, {E[1]:g}, {E[2]:g}) V/cm,"
                 f" c axis {cfg.get('cAxis')}", x=0.5, y=1.02, fontsize=16)
    ss.save(fig, f"{prefix}_{tag}".replace("+", "p").replace("/", "_"))
