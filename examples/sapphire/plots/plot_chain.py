#!/usr/bin/env python3
"""Full chain from an energy deposit (macros/hit.mac).

Usage: python3 plots/plot_chain.py [prefix]   (default: hit)
Reads <prefix>_tracks.csv and <prefix>_events.csv; writes
figures/<prefix>_chain.png/.pdf with four panels:
 (a) charge collected per event at each electrode, vs the number of pairs;
 (b) bare-electron lifetime before it becomes a polaron (LO cascade);
 (c) arrival time of electron polarons at the electrodes;
 (d) lateral distance of the arrival point from the hit (x-y).
Prints the fates of every particle type and the charge balance.
Charges are weighted (track weight, from G4CMP downsampling).
"""
import numpy as np
import matplotlib
import matplotlib.pyplot as plt
import sstyle as ss

prefix = ss.prefix_arg("hit")
tr, meta = ss.read(f"{prefix}_tracks.csv")
ev, _ = ss.read(f"{prefix}_events.csv")
cfg = ss.config(meta)
print(f"{prefix}: {ss.provenance(meta)}; {len(ev)} events, E_hit "
      f"{ev['Ehit_eV'][0]/1e3:g} keV, field ({ev['Ex_Vcm'][0]:g}, "
      f"{ev['Ey_Vcm'][0]:g}, {ev['Ez_Vcm'][0]:g}) V/cm")
for p in dict.fromkeys(tr["particle"]):
    q = tr[tr["particle"] == p]
    f, c = np.unique(q["fate"], return_counts=True)
    print(f"  {p:26s} n {len(q):6d} (weighted {q['weight'].sum():8.1f}): "
          + ", ".join(f"{a} {b}" for a, b in zip(f, c)))
npair = ev["n_e"]
print(f"  pairs per event: mean {npair.mean():.1f} (tracks; weights "
      f"{np.unique(tr['weight'])[:3]})")
print(f"  Q_top {ev['Q_top_e'].mean():+.1f}, Q_bottom {ev['Q_bottom_e'].mean():+.1f},"
      f" Q_wall {ev['Q_wall_e'].mean():+.1f} e per event (mean); trapped e "
      f"{ev['n_trapped_e'].mean():.1f}, h {ev['n_trapped_h'].mean():.1f}, "
      f"recombined {ev['n_recombined'].mean():.1f}")

fig, axs = plt.subplots(2, 2, figsize=(14, 10.5),
                        gridspec_kw={"hspace": 0.38, "wspace": 0.3})
ax = axs[0, 0]
ax.plot(np.arange(len(ev)), ev["Q_top_e"], "o", ms=7, color=ss.VERMIL,
        label="top electrode")
ax.plot(np.arange(len(ev)), ev["Q_bottom_e"], "s", ms=7, color=ss.BLUE,
        label="bottom electrode")
ax.plot(np.arange(len(ev)), -npair, "_", ms=14, mew=2, color="0.3",
        label=r"$-N_{pairs}$")
ax.set_xlabel("event")
ax.set_ylabel("charge collected (e)")
ax.set_title("(a) Charge at the electrodes", loc="left", fontsize=16)
ax.legend(loc="best")

ax = axs[0, 1]
b = tr[tr["particle"] == "G4CMPDriftElectron"]
life = (b["t1_ns"] - b["t0_ns"]) * 1e3                    # ps
if len(life):
    ax.hist(life, bins=np.geomspace(max(life[life > 0].min(), 1e-3), life.max()*1.01, 40),
            weights=b["weight"], color=ss.BLUE, histtype="step", lw=2)
    ax.set_xscale("log")
    ax.xaxis.set_minor_formatter(matplotlib.ticker.NullFormatter())
    print(f"  bare e- lifetime: median {np.median(life):.3f} ps")
ax.set_xlabel("bare e$^-$ lifetime (ps)")
ax.set_ylabel("electrons (weighted)")
ax.set_title("(b) LO cascade to polaron", loc="left", fontsize=16)

ax = axs[1, 0]
p = tr[(tr["particle"] == "G4CMPDriftElectronPolaron")
       & np.isin(tr["fate"], ["top", "bottom"])]
if len(p):
    ax.hist(p["t1_ns"], bins=40, weights=p["weight"], color=ss.SKY,
            histtype="stepfilled", alpha=0.7, edgecolor=ss.BLUE)
    print(f"  e-polaron arrival time: median {np.median(p['t1_ns']):.3f} ns")
ax.set_xlabel("arrival time (ns)")
ax.set_ylabel("e$^-$ polarons (weighted)")
ax.set_title("(c) Arrival at the electrode", loc="left", fontsize=16)

ax = axs[1, 1]
if len(p):
    rho = np.hypot(p["x1_um"] - p["x0_um"], p["y1_um"] - p["y0_um"])
    ax.hist(rho, bins=40, weights=p["weight"], color=ss.SKY,
            histtype="stepfilled", alpha=0.7, edgecolor=ss.BLUE)
    print(f"  lateral spread at arrival: median {np.median(rho):.1f} um")
ax.set_xlabel(r"lateral distance from the hit ($\mu$m)")
ax.set_ylabel("e$^-$ polarons (weighted)")
ax.set_title("(d) Spread at the electrode", loc="left", fontsize=16)
fig.suptitle(f"{ev['Ehit_eV'][0]/1e3:g} keV hit, E = ({ev['Ex_Vcm'][0]:g}, "
             f"{ev['Ey_Vcm'][0]:g}, {ev['Ez_Vcm'][0]:g}) V/cm, "
             f"{float(cfg.get('T_K', 0))*1e3:g} mK", y=0.95, fontsize=16)
ss.save(fig, f"{prefix}_chain")
