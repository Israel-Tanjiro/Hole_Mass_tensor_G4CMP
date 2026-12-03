#!/usr/bin/env python3
"""Drift velocity vs field: electron polarons and bare holes, field parallel
and perpendicular to c.

Usage: python3 plots/plot_vdrift.py [prefix]   (default: vdrift)
Reads <prefix>_tracks.csv from macros/vdrift.mac (tags <P>_<z|x>_<E>).
Per track: v = (r1 - r0).E_hat / (t1 - t0), i.e. displacement along the
field over the track's lifetime (electrons: the polaron track, from its
creation after the LO cascade; bare holes: the hole track).  Tracks need not
reach an electrode.  Includes the acceleration from rest (short at these
fields; check t vs the lifetime in the printout).  Mean +- standard error.
With c along z (default cAxis normal): z = parallel to c, x = perpendicular.
Bottom panel: v_par / v_perp.
"""
import numpy as np
import matplotlib
import matplotlib.pyplot as plt
import sstyle as ss

prefix = ss.prefix_arg("vdrift")
tr, meta = ss.read(f"{prefix}_tracks.csv")
cfg = ss.config(meta)
print(f"{prefix}: {ss.provenance(meta)}; c axis {cfg.get('cAxis')}")
par_dir = "z" if cfg.get("cAxis", "normal") == "normal" else "x"

SERIES = {"e-": ("G4CMPDriftElectronPolaron", ss.SKY, r"e$^-$ polaron"),
          "h+bare": ("G4CMPDriftHole", ss.VERMIL, r"bare h$^+$")}
res = {}
print(f"{'tag':16s} {'n':>4s} {'v (m/s)':>10s} {'+-':>8s} {'t_life med ns':>13s}"
      f" {'fates'}")
for tag in dict.fromkeys(tr["tag"]):
    P, d, E = tag.rsplit("_", 2)
    part = SERIES[P][0]
    s = tr[(tr["tag"] == tag) & (tr["particle"] == part)]
    Ev = np.array([s["Ex_Vcm"][0], s["Ey_Vcm"][0], s["Ez_Vcm"][0]])
    eh = Ev / np.linalg.norm(Ev)
    dr = np.stack([s["x1_um"] - s["x0_um"], s["y1_um"] - s["y0_um"],
                   s["z1_um"] - s["z0_um"]], axis=1) @ eh        # um
    dt = s["t1_ns"] - s["t0_ns"]
    ok = dt > 0
    v = np.abs(dr[ok] / dt[ok]) * 1e3                              # m/s
    m, se = v.mean(), v.std(ddof=1) / np.sqrt(len(v))
    res[(P, d, float(E))] = (m, se)
    f, c = np.unique(s["fate"], return_counts=True)
    print(f"{tag:16s} {len(v):4d} {m:10.0f} {se:8.0f} {np.median(dt):13.4g}  "
          + ", ".join(f"{a} {b}" for a, b in zip(f, c)))

fig, (ax, rx) = plt.subplots(2, 1, figsize=(8.5, 8.5), sharex=True,
                             gridspec_kw={"height_ratios": (3, 1.2), "hspace": 0.06})
for P, (part, col, lab) in SERIES.items():
    for d, mk, mfc, dl in ((par_dir, "o", col, r"$E\parallel c$"),
                           ("x" if par_dir == "z" else "z", "s", "white", r"$E\perp c$")):
        k = sorted(e for (p, dd, e) in res if p == P and dd == d)
        if not k:
            continue
        y = np.array([res[(P, d, e)] for e in k])
        ax.errorbar(k, y[:, 0] / 1e3, yerr=y[:, 1] / 1e3, fmt=mk + "-", ms=8,
                    color=col, mfc=mfc, lw=1.2, label=f"{lab}, {dl}")
    kp = sorted(e for (p, dd, e) in res if p == P and dd == par_dir)
    kq = [e for e in kp if (P, "x" if par_dir == "z" else "z", e) in res]
    if kq:
        a = np.array([res[(P, par_dir, e)] for e in kq])
        b = np.array([res[(P, "x" if par_dir == "z" else "z", e)] for e in kq])
        r = a[:, 0] / b[:, 0]
        sr = r * np.hypot(a[:, 1] / a[:, 0], b[:, 1] / b[:, 0])
        rx.errorbar(kq, r, yerr=sr, fmt="D-", ms=7, color=col, lw=1.2)
        print(f"{P}: v_par/v_perp = " + ", ".join(f"{e:g} V/cm {x:.3f}+-{s_:.3f}"
                                                   for e, x, s_ in zip(kq, r, sr)))
ax.set_xscale("log"); ax.set_yscale("log")
ax.yaxis.set_major_formatter(matplotlib.ticker.FuncFormatter(lambda v, _: f"{v:g}"))
ax.yaxis.set_minor_formatter(matplotlib.ticker.FuncFormatter(
    lambda v, _: f"{v:g}" if f"{v:g}"[0] in "2345" else ""))
ax.set_ylabel("drift velocity (km/s)")
ax.set_title(f"Drift velocity at T = {float(cfg.get('T_K', 0))*1e3:g} mK",
             loc="left", fontsize=16)
ax.legend(loc="upper left")
rx.axhline(1, color="0.5", lw=1.2, ls="--")
rx.set_xscale("log")
rx.set_xlabel("field |E| (V/cm)")
rx.set_ylabel(r"$v_\parallel / v_\perp$")
ss.save(fig, f"{prefix}_vdrift")
