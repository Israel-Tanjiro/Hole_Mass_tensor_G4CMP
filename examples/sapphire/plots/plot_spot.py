#!/usr/bin/env python3
"""Landing points of bare holes on the top electrode (macros/spot.mac).

Usage: python3 plots/plot_spot.py [prefix]   (default: spot)
Reads <prefix>_tracks.csv; for each tag, the x-y points where holes reached
the top electrode (fate 'top'), launched from the point source.
Reference for the ballistic tag ('noLuke'): the same motion computed
directly, dP/dt = qE with P = M v (M = diag(m_par along c, m_perp, m_perp)),
from the gun energy with isotropic velocity directions (G4CMP launches along
the kinetic momentum, parallel to v), until z reaches the electrode.
Masses: sapphire hmass_tensor 6.3 6.3 0.36 (CrystalMaps/Al2O3/config.txt).
Prints spreads, extents and the KS distance between simulation and the
direct calculation, per axis.
"""
import numpy as np
import matplotlib.pyplot as plt
import sstyle as ss

M_PERP, M_PAR, ME, Q = 6.3, 0.36, 9.1093837015e-31, 1.602176634e-19
prefix = ss.prefix_arg("spot")
tr, meta = ss.read(f"{prefix}_tracks.csv")
cfg = ss.config(meta)
t_um = float(cfg["thickness_mm"]) * 1e3
c_in_plane = cfg.get("cAxis") == "inplane"
print(f"{prefix}: {ss.provenance(meta)}; c axis {cfg.get('cAxis')}")


def ballistic(E0_eV, Ez_Vcm, z0_um, n=200000, seed=1):
    """Direct calculation: landing (x, y) in um; c along x if in plane."""
    m = np.array([M_PAR, M_PERP, M_PERP] if c_in_plane else
                 [M_PERP, M_PERP, M_PAR]) * ME
    rng = np.random.default_rng(seed)
    u = rng.normal(size=(n, 3)); u /= np.linalg.norm(u, axis=1)[:, None]
    v = np.sqrt(2 * E0_eV * Q / (u**2 * m).sum(1))[:, None] * u
    a = Q * Ez_Vcm * 1e2 / m[2]
    d = (t_um / 2 - z0_um) * 1e-6
    t = (-v[:, 2] + np.sqrt(v[:, 2]**2 + 2 * a * d)) / a
    return v[:, 0] * t * 1e6, v[:, 1] * t * 1e6, t * 1e9


def ks(a, b):
    a, b = np.sort(a), np.sort(b)
    g = np.concatenate([a, b])
    return np.abs(np.searchsorted(a, g, "right") / len(a)
                  - np.searchsorted(b, g, "right") / len(b)).max()


tags = list(dict.fromkeys(tr["tag"]))
fig, axs = plt.subplots(2, len(tags), figsize=(7 * len(tags), 11),
                        gridspec_kw={"height_ratios": (2.2, 1), "hspace": 0.3},
                        squeeze=False)
for j, tag in enumerate(tags):
    s = tr[(tr["tag"] == tag) & (tr["fate"] == "top")]
    n_all = np.sum(tr["tag"] == tag)
    x, y = s["x1_um"] - s["x0_um"], s["y1_um"] - s["y0_um"]
    print(f"[{tag}] {len(s)}/{n_all} at the top electrode; std x {x.std():.2f} um, "
          f"std y {y.std():.2f} um (ratio {x.std()/y.std():.2f}); max |x| "
          f"{np.abs(x).max():.1f}, max |y| {np.abs(y).max():.1f} um; mean arrival "
          f"{(s['t1_ns']-s['t0_ns']).mean():.3f} ns")
    ax, hx = axs[0, j], axs[1, j]
    ax.plot(x, y, ".", ms=4, color=ss.VERMIL, alpha=0.6, label="Geant4")
    if tag == "noLuke":
        bx, by, bt = ballistic(s["E0_eV"][0], s["Ez_Vcm"][0], s["z0_um"][0])
        X, Y = np.abs(bx).max(), np.abs(by).max()
        ph = np.linspace(0, 2 * np.pi, 300)
        ax.plot(X * np.cos(ph), Y * np.sin(ph), color=ss.BLACK, lw=1.5,
                label=f"direct calculation: outline\n{2*X:.1f} x {2*Y:.1f} $\\mu$m")
        print(f"  direct calculation: std x {bx.std():.2f}, std y {by.std():.2f} um;"
              f" outline {X:.1f} x {Y:.1f} um (ratio {X/Y:.2f}); mean arrival "
              f"{bt.mean():.3f} ns; KS distance x {ks(x, bx):.3f}, y {ks(y, by):.3f}"
              f" (n = {len(s)}: 5% critical ~ {1.36/np.sqrt(len(s)):.3f})")
        bins = np.linspace(-X * 1.1, X * 1.1, 45)
        w = len(s) * np.diff(bins)[0]
        hx.hist(x, bins=bins, histtype="step", lw=2, color=ss.VERMIL, label="Geant4, x")
        hx.hist(y, bins=bins, histtype="step", lw=2, color=ss.BLUE, label="Geant4, y")
        for arr, col in ((bx, ss.VERMIL), (by, ss.BLUE)):
            h, e = np.histogram(arr, bins=bins, density=True)
            hx.plot(0.5 * (e[1:] + e[:-1]), h * w, color=col, lw=1, ls="--")
        hx.plot([], [], color="0.3", ls="--", lw=1, label="direct calculation")
    else:
        lim = max(np.abs(x).max(), np.abs(y).max()) * 1.1
        bins = np.linspace(-lim, lim, 45)
        hx.hist(x, bins=bins, histtype="step", lw=2, color=ss.VERMIL, label="x")
        hx.hist(y, bins=bins, histtype="step", lw=2, color=ss.BLUE, label="y")
    ax.set_aspect("equal", adjustable="datalim")
    ax.set_xlabel(r"$x$ ($\mu$m)" + ("  (along c)" if c_in_plane else ""))
    ax.set_ylabel(r"$y$ ($\mu$m)")
    ax.set_title(f"{tag}: bare h$^+$, {s['E0_eV'][0]*1e3:g} meV, "
                 f"{s['Ez_Vcm'][0]:g} V/cm", loc="left", fontsize=16)
    ax.legend(loc="upper right", fontsize=13)
    hx.set_xlabel(r"position ($\mu$m)")
    hx.set_ylabel("holes per bin")
    hx.legend(loc="upper right", fontsize=13)
ss.save(fig, f"{prefix}_spot")
