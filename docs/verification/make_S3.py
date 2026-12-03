#!/usr/bin/env python3
"""S3 - Coulomb dynamics of e-polarons near trapped charges, recombination
and the bound-pair time limit (sapphire, zero applied field).

References (independent, from the constants in the CSV headers):
  fly-by: Kepler conic in the basal plane, where the field of a point
    charge is isotropic with eps_eff = sqrt(eps_perp eps_par):
    U(r) = -q k / r,  k = e^2 / (4 pi eps0 eps_eff);  r(theta) = L^2 /
    (m k_s + |A| cos(theta - theta_A)), A = p x L - m k_s r_hat (signed
    k_s); and E = KE + U_trunc constant (U shifted to 0 at rho = R_cut).
  capture: Luke phonons + release + deposits = E0 = Egap - E_ST + KE0 + U0.
  bound orbit: circular, r = r0 = 10 um, recorded as a bound pair at 200 ns.
"""
import numpy as np
import matplotlib.pyplot as plt
import vstyle as vs

# e^2/(4 pi eps0) in eV um, with eps0 = 1/(mu0 c^2), mu0 = 4 pi 1e-7 exactly
# as in CLHEP (the code's constants)
EPS0 = 1.0 / (4e-7 * np.pi * 299792458.0**2)
KE2 = 1.602176634e-19 / (4 * np.pi * EPS0) * 1e6

# ------------------------------------------------------------ fly-by
fb, mfb = vs.read("S3_flyby.csv")
k = vs.constants(mfb["S3_flyby"])
ep, ea, eb, Rcut = k["eps_perp"], k["eps_par"], k["eps"], k["R_cut_um"]
mc2 = k["m*c2_eV"]
keff = KE2 / np.sqrt(ep * ea)        # eV um, in-plane
krho = KE2 * np.sqrt(eb) / (ep * np.sqrt(ea))


def U_trunc(q, x, y, z):             # polaron (-e) potential energy, eV
    rho = np.sqrt(eb * ((x * x + y * y) / ep + z * z / ea))
    return np.where(rho < Rcut, -q * krho * (1 / rho - 1 / Rcut), 0.0)


def conic(q, x0, y0, KE0, dirx=(1.0, 0.0)):
    """Kepler orbit from the initial state; returns r(theta) function."""
    ks = q * keff                                    # signed, eV um
    pc = np.sqrt(2 * KE0 * mc2)                       # eV (non-relativistic)
    p = pc * np.array([dirx[0], dirx[1], 0.0])
    r0 = np.array([x0, y0, 0.0])
    L = np.cross(r0, p)                               # eV um (times c)
    A = np.cross(p, L) - mc2 * ks * r0 / np.linalg.norm(r0)
    thA = np.arctan2(A[1], A[0]); Am = np.linalg.norm(A); L2 = L @ L
    return lambda th: L2 / (mc2 * ks + Am * np.cos(th - thA))


fig, axes = plt.subplots(2, 2, figsize=(15, 8.5), sharex="col",
                         gridspec_kw={"height_ratios": (3, 1), "hspace": 0.06,
                                      "wspace": 0.3})
print(f"S3 fly-by ({vs.provenance(mfb)}): eps_eff = {np.sqrt(ep*ea):.4f},"
      f" R_cut = {Rcut:.1f} um")
for case, q, col in (("plus", 1.0, vs.BLUE), ("minus", -1.0, vs.VERMIL)):
    s = fb[fb["case"] == case]
    x, y, z = s["x_um"], s["y_um"], s["z_um"]
    t, KE = s["t_ns"], s["KE_ueV"] * 1e-6
    r = np.sqrt(x * x + y * y)
    th = np.arctan2(y, x)
    rc = conic(q, -50.0, 20.0, 80e-6)
    res = r - rc(th)
    E = KE + U_trunc(q, x, y, z)
    E0 = E[0]
    ks = q * keff
    Etot = 80e-6 - ks / np.hypot(50.0, 20.0)
    rmin_k = (-ks + np.sqrt(ks**2 + 4 * Etot * 80e-6 * 20.0**2)) / (2 * Etot)
    print(f"  {'+e' if q > 0 else '-e'}: r_min = {r.min():.7f} um, Kepler {rmin_k:.7f}"
          f" (rel {(r.min()-rmin_k)/rmin_k:+.1e}); max |r - r_conic| ="
          f" {np.abs(res).max()*1e3:.2e} nm; max |E - E0| ="
          f" {np.abs(E-E0).max()*1e6:.2e} ueV over {len(s)} steps; |z| max {np.abs(z).max():.1e} um")
    ax = axes[0, 0]
    thf = np.linspace(th.min(), th.max(), 800)
    ax.plot(rc(thf) * np.cos(thf), rc(thf) * np.sin(thf), color=col, lw=4, alpha=0.35,
            label=f"Kepler conic ({'+e' if q > 0 else '-e'})")
    ax.plot(x[::40], y[::40], "o", ms=3, color=col,
            label=f"Geant4 ({'+e, attractive' if q > 0 else '-e, repulsive'})")
    axes[1, 0].plot(x, res * 1e9, color=col, lw=1.2)          # um -> fm
    axes[0, 1].plot(t, (E - E0) * 1e18, color=col, lw=1.2,   # eV -> 1e-12 ueV
                    label=f"{'+e' if q > 0 else '-e'}")
    axes[1, 1].plot(t, KE * 1e6, color=col, lw=1.2)
ax = axes[0, 0]
ax.plot([0], [0], "k+", ms=14, mew=2.5)
ax.set_ylabel(r"y ($\mu$m)")
ax.set_ylim(10, 45)
ax.legend(fontsize=12, loc="upper left")
ax.set_title("80 μeV polaron past a trapped charge", loc="left")
axes[1, 0].axhline(0, color="k", lw=1)
axes[1, 0].set_ylabel(r"$r-r_{\rm Kepler}$" "\n(fm)")
axes[1, 0].set_xlabel(r"x ($\mu$m)")
axes[0, 1].axhline(0, color="k", lw=1)
axes[0, 1].set_ylabel(r"$KE+U-E_0$ ($10^{-12}\,\mu$eV)")
axes[0, 1].set_title("Energy is conserved along the track", loc="left")
axes[0, 1].legend(loc="lower left")
axes[1, 1].set_ylabel(r"KE ($\mu$eV)")
axes[1, 1].set_xlabel("time (ns)")
vs.save(fig, "S3_flyby")

# ------------------------------------------------------------ capture
cp, mcp = vs.read("S3_capture.csv")
ce, mce = vs.read("S3_capture_events.csv")
kc = vs.constants(mce["S3_capture_events"])
Egap, Est = kc["Egap_eV"], kc["E_ST_eV"]
E0 = Egap - Est + (ce["KE0_ueV"] + ce["U0_ueV"]) * 1e-6
out = ce["E_release_eV"] + (ce["E_luke_ueV"] + ce["E_deposit_ueV"]) * 1e-6
res = out - E0
ncap = int(ce["captured"].sum()); nb = int(ce["bound"].sum())
print(f"S3 capture ({vs.provenance(mce)}): {ncap}/{len(ce)} captured, {nb} bound;"
      f" U0 = {ce['U0_ueV'][0]:.3f} ueV; Luke phonons per event {ce['n_luke'].mean():.1f}")
print(f"  max |Luke + release + deposits - E0| = {np.abs(res).max()*1e6:.2e} ueV"
      f" (E0 = {E0[0]:.6f} eV)")

fig = plt.figure(figsize=(15, 7))
gs = fig.add_gridspec(2, 2, height_ratios=(3, 1), hspace=0.06, wspace=0.3)
ax = fig.add_subplot(gs[:, 0])
ax.plot(cp["x_nm"], cp["y_nm"], color=vs.BLUE, lw=0.4, alpha=0.6,
        label="Geant4, event 0")
luke = cp["process"] == "G4CMPLukeScattering"
ax.plot(cp["x_nm"][luke], cp["y_nm"][luke], "o", ms=7, color=vs.ORANGE,
        label="Luke emission")
ax.plot(cp["x_nm"][0], cp["y_nm"][0], "s", ms=9, color=vs.GREEN, label="start")
ax.plot(cp["x_nm"][-1], cp["y_nm"][-1], "*", ms=16, color=vs.VERMIL,
        label=f"capture (t = {cp['t_ns'][-1]:.2f} ns)")
ax.plot([0], [0], "k+", ms=14, mew=2.5)
ax.set_aspect("equal")
ax.set_xlabel("x (nm)"); ax.set_ylabel("y (nm)")
ax.set_title("Bound polaron orbits and is captured", loc="left")
ax.legend(fontsize=13, loc="upper left", bbox_to_anchor=(0.0, -0.16), ncol=2)
ax2 = fig.add_subplot(gs[0, 1]); rx2 = fig.add_subplot(gs[1, 1], sharex=ax2)
ev = ce["event"]
ax2.plot(ev, E0, "-", color=vs.REF, label=r"$E_{\rm gap}-E_{\rm ST}+KE_0+U_0$")
ax2.plot(ev, out, "o", ms=8, color=vs.SIM, label="Luke + release + deposits")
ax2.plot(ev, ce["E_release_eV"], "D", ms=6, color=vs.SKY, label="release alone")
ax2.set_ylabel("energy (eV)")
ax2.legend(fontsize=12, loc="lower left")
ax2.set_title("Energy of each captured pair", loc="left")
plt.setp(ax2.get_xticklabels(), visible=False)
rx2.axhline(0, color=vs.REF, lw=1.5)
rx2.plot(ev, res * 1e6 * 1e8, "o", ms=6, color=vs.SIM)
rx2.set_ylabel(r"out $-E_0$" "\n" r"($10^{-8}\,\mu$eV)")
rx2.set_xlabel("event")
vs.save(fig, "S3_capture")

# ------------------------------------------------------------ bound orbit
ob, mob = vs.read("S3_orbit.csv")
r0 = 10.0
dr = (ob["r_um"] - r0) * 1e3
print(f"S3 orbit ({vs.provenance(mob)}): {len(ob)} steps to t = {ob['t_ns'][-1]:.2f} ns,"
      f" max |r - r0| = {np.abs(dr).max():.2e} nm, bound pair recorded: {int(ob['bound'][0])}")
fig, ax, rx = vs.comparison(figsize=(9, 6.5))
ax.plot(ob["t_ns"], ob["r_um"], color=vs.SIM, lw=2, label="Geant4")
ax.axhline(r0, color=vs.REF, ls="--", lw=1.5, label=r"$r_0$ = 10 $\mu$m")
ax.axvline(200, color=vs.BLUE, ls=":", lw=2)
ax.text(198, 10.02, "time limit:\nbound pair", ha="right", va="bottom",
        color=vs.BLUE, fontsize=13)
ax.set_ylim(9.9, 10.1)
ax.set_ylabel(r"$r$ ($\mu$m)")
ax.set_title("Circular orbit below the Luke threshold", loc="left")
ax.legend(loc="lower left")
rx.axhline(0, color=vs.REF, lw=1.5)
rx.plot(ob["t_ns"], dr * 1e6, color=vs.SIM, lw=1)
rx.set_ylabel(r"$r-r_0$ (fm)")
rx.set_xlabel("time (ns)")
vs.save(fig, "S3_orbit")
