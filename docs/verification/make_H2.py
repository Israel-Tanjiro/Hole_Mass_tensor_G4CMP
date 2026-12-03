#!/usr/bin/env python3
"""H2 - anisotropic drift of bare holes in a field (hole mass tensor).

Run: bare holes (self-trapping inactivated) start nearly at rest and drift
in a uniform field E (1, 3, 10 V/cm) along c, perpendicular to c, and at
45 deg; scattering is hole Luke (acoustic) emission, computed in the
Herring-Vogt (HV) frame where the hole mass is isotropic (m_h = conductivity
mass).  Drift velocity = slope of the mean position over the late half of
0.5-10 ns.

References (both exact consequences of an isotropic problem in the HV frame,
x_HV = (M/m_h)^1/2 x, E_HV = (M/m_h)^-1/2 E; they hold for any field
strength, ohmic or Luke-saturated):
  (a) direction: v_drift || M^-1 E, i.e. tan(theta_v) = (m_par/m_perp)
      tan(theta_E) from c (41.7 deg off E at 45 deg);
  (b) collapse: v_HV || E_HV, and |v_HV| is one function of |E_HV| for every
      field direction.  The function itself is not known analytically (Luke
      emission near the sound speed); the reference line is one smooth curve
      (ln v quadratic in ln E) fitted to all nine points, so (b) tests the
      collapse, not the curve.
(a) uses the signed deviation from M^-1 E in the plane of E and c, and the
    out-of-plane velocity component (an unsigned angle from c is biased > 0
    at theta = 0).
Note: the speed ratio v(E||c)/v(E perp c) = m_perp/m_par = 17.5 holds only
for a field-independent (ohmic) mobility; at 20 mK the drift is pinned just
above the sound speed in the HV frame, which gives sqrt(17.5) = 4.18 times
a weak field factor (printed, not a pass criterion).  Reference changed
2026-12-02 (Israel), see DECISIONS.md.
Data: data/H2.csv from tests/verifyPolaron H2.
"""
import numpy as np
import matplotlib.pyplot as plt
import vstyle as vs

M_PERP, M_PAR = 6.3, 0.36
M_H = 3.0 / (2.0 / M_PERP + 1.0 / M_PAR)                # conductivity mass
S = np.diag(np.sqrt(np.array([M_PERP, M_PERP, M_PAR]) / M_H))   # (M/m_h)^1/2
CFG = {"par_c": (0.0, vs.BLUE, "o", r"$E \parallel c$"),
       "perp_c": (90.0, vs.PURPLE, "s", r"$E \perp c$"),
       "45deg": (45.0, vs.GREEN, "D", r"$E$ at 45$^\circ$")}
FIELDS = (1, 3, 10)

d, meta = vs.read("H2.csv")
print(f"H2 ({vs.provenance(meta)}): m_h = {M_H:.4f} m_e")


def drift(cfg, E):
    s = d[(d["config"] == cfg) & (d["E_V_cm"] == E)]
    t = s["t_ns"]
    k = len(t) // 2                                     # late half: steady drift
    v, sv = [], []
    for c in ("x_um", "y_um", "z_um"):
        w = 1.0 / np.maximum(s[f"s{c[0]}_um"][k:], 1e-12) ** 2
        coef, cov = np.polyfit(t[k:], s[c][k:], 1, w=np.sqrt(w), cov="unscaled")
        v.append(coef[0] * 1e3); sv.append(np.sqrt(cov[0, 0]) * 1e3)   # m/s
    Ed = np.array([s["Ex"][0], s["Ey"][0], s["Ez"][0]])
    return np.array(v), np.array(sv), Ed * E


def theta_c(vec):                                      # angle from c, 0-90 deg
    return np.degrees(np.arctan2(np.hypot(vec[0], vec[1]), abs(vec[2])))


def theta_ref(thE):
    return np.degrees(np.arctan((M_PAR / M_PERP) * np.tan(np.radians(thE))))


rng = np.random.default_rng(20261202)                   # error propagation only
rows = []
for cfg in CFG:
    for E in FIELDS:
        v, sv, Ev = drift(cfg, E)
        samp = v + sv * rng.standard_normal((4000, 3))
        th = theta_c(v)
        # E lies in the x-z plane: signed deviation from u = M^-1 E in that
        # plane, n = in-plane normal; y is out of plane.  Signed, so unbiased
        # at theta = 0 and 90 deg (an unsigned angle from c is >= 0).
        u = np.array([Ev[0] / M_PERP, 0.0, Ev[2] / M_PAR]); u /= np.linalg.norm(u)
        n = np.array([u[2], 0.0, -u[0]])
        dev = np.degrees(np.arctan2(v @ n, v @ u))
        sdev = np.degrees(np.sqrt((n**2) @ sv**2) / abs(v @ u))
        zy = v[1] / sv[1]
        sth = sdev
        vh, Eh = S @ v, np.linalg.inv(S) @ Ev
        svh = np.std([np.linalg.norm(S @ x) for x in samp])
        ang_hv = np.degrees(np.arccos(vh @ Eh / np.linalg.norm(vh) / np.linalg.norm(Eh)))
        rows.append(dict(cfg=cfg, E=E, thE=CFG[cfg][0], th=th, sth=sth,
                         dev=dev, sdev=sdev, zy=zy,
                         ref=theta_ref(CFG[cfg][0]), v=np.linalg.norm(v),
                         Eh=np.linalg.norm(Eh), vh=np.linalg.norm(vh), svh=svh,
                         ang_hv=ang_hv))

# (a) direction
print(f"{'config':7s} {'E V/cm':>6s} {'theta_v':>8s} {'dev':>7s} {'+-':>5s} {'z_dev':>6s} {'z_y':>6s}"
      f" {'|v| m/s':>8s} {'|E_HV|':>7s} {'|v_HV|':>7s} {'ang(vHV,EHV)':>12s}")
za = []
for r in rows:
    z = r["dev"] / r["sdev"]
    za += [z, r["zy"]]
    print(f"{r['cfg']:7s} {r['E']:6d} {r['th']:8.3f} {r['dev']:+7.3f} {r['sdev']:5.2f}"
          f" {z:+6.2f} {r['zy']:+6.2f} {r['v']:8.0f} {r['Eh']:7.3f} {r['vh']:7.0f} {r['ang_hv']:12.2f}")
za = np.array(za)
print(f"(a) direction vs M^-1 E (in-plane deviation and out-of-plane component,"
      f" signed): chi2/ndf = {np.sum(za**2):.1f}/{len(za)}, max |z| = {np.abs(za).max():.2f}")

# (b) collapse in the HV frame: power-law fit to all nine points
Eh = np.array([r["Eh"] for r in rows]); vh = np.array([r["vh"] for r in rows])
svh = np.array([r["svh"] for r in rows])
coef = np.polyfit(np.log(Eh), np.log(vh), 2, w=vh / svh)
fit = lambda x: np.exp(np.polyval(coef, np.log(x)))
zb = (vh - fit(Eh)) / svh
print(f"(b) HV collapse, smooth curve ln v = quadratic in ln E: "
      f"chi2/ndf = {np.sum(zb**2):.1f}/{len(zb)-3}, max |z| = "
      f"{np.abs(zb).max():.2f}; max angle(v_HV, E_HV) = "
      f"{max(r['ang_hv'] for r in rows):.2f} deg")
sp = {(r["cfg"], r["E"]): r["v"] for r in rows}
print("    speed ratio v(E||c)/v(E perp c): " + ", ".join(
    f"{E} V/cm {sp[('par_c', E)] / sp[('perp_c', E)]:.3f}" for E in FIELDS)
    + f"  (saturated: sqrt(m_perp/m_par) = {np.sqrt(M_PERP / M_PAR):.3f}"
    f" x field factor; ohmic: {M_PERP / M_PAR:.1f})")

# Figure
fig, axs = plt.subplots(2, 2, figsize=(15, 7.5), sharex="col",
                        gridspec_kw={"height_ratios": (3, 1), "hspace": 0.06,
                                     "wspace": 0.28})
ax, rx, bx, sx = axs[0, 0], axs[1, 0], axs[0, 1], axs[1, 1]
tE = np.linspace(0, 90, 400)
ax.plot(tE, theta_ref(tE), color=vs.REF,
        label=r"$\tan\theta_v = (m_\parallel/m_\perp)\tan\theta_E$")
ax.plot(tE, tE, color=vs.SKY, ls="--", lw=1.5, label=r"along $E$ (isotropic)")
for i, E in enumerate(FIELDS):
    s = [r for r in rows if r["E"] == E]
    off = (i - 1) * 1.5                                  # deg, for visibility
    ax.errorbar([r["thE"] + off for r in s], [r["th"] for r in s],
                yerr=[r["sth"] for r in s], fmt="o", ms=7, color=vs.SIM,
                mfc=("white", vs.SIM, "0.5")[i],
                label=f"Geant4, {E} V/cm")
    rx.errorbar([r["thE"] + off for r in s], [r["dev"] for r in s],
                yerr=[r["sdev"] for r in s], fmt="o", ms=7, color=vs.SIM,
                mfc=("white", vs.SIM, "0.5")[i])
ax.set_ylabel(r"drift angle from $c$, $\theta_v$ (deg)")
ax.set_ylim(-3, 95)
ax.set_title("(a) Drift direction follows $M^{-1}E$", loc="left", fontsize=15)
ax.legend(loc="upper left", fontsize=13)
rx.axhline(0, color=vs.REF, lw=1.5)
rx.set_xlabel(r"field angle from $c$, $\theta_E$ (deg)")
rx.set_ylabel("deviation from\n" r"$M^{-1}E$ (deg)")
rx.set_xlim(-5, 95); rx.set_ylim(-4, 4)

xx = np.geomspace(Eh.min() / 1.3, Eh.max() * 1.3, 200)
bx.plot(xx, fit(xx) / 1e3, color=vs.REF, label="one smooth curve, fit to all points")
for cfg, (thE, col, mk, lab) in CFG.items():
    s = [r for r in rows if r["cfg"] == cfg]
    bx.errorbar([r["Eh"] for r in s], [r["vh"] / 1e3 for r in s],
                yerr=[r["svh"] / 1e3 for r in s], fmt=mk, ms=8, color=col,
                label=f"Geant4, {lab}")
    sx.errorbar([r["Eh"] for r in s], [r["vh"] / fit(r["Eh"]) for r in s],
                yerr=[r["svh"] / fit(r["Eh"]) for r in s], fmt=mk, ms=8, color=col)
bx.set_xscale("log")
bx.set_ylabel(r"$|v_{HV}|$ (km/s)")
bx.set_title("(b) One curve in the Herring-Vogt frame", loc="left", fontsize=15)
bx.legend(loc="upper left", fontsize=13)
sx.axhline(1, color=vs.REF, lw=1.5)
sx.set_xlabel(r"$|E_{HV}|$ (V/cm)")
sx.set_ylabel("sim / fit")
sx.set_ylim(0.97, 1.03)
vs.save(fig, "H2")
