#!/usr/bin/env python3
"""H2 - anisotropic drift of bare holes in a field (hole mass tensor).

Reference (ballistic acceleration between scatterings, a = M^-1 q E):
  direction of v_drift: tan(theta_v) = (m_par/m_perp) tan(theta_E) from c;
  speed ratio v(E || c) / v(E perp c) = m_perp / m_par = 17.5 at equal field.
Scattering model in the run: G4CMP Luke (acoustic) emission for holes with
the conductivity mass and acDeform_h (placeholder), as the code is.

STATUS 2026-12-03: the run drifts along E with an isotropic speed (bare-hole
transport does not use the mass tensor), so it disagrees with the reference.
Per docs/NEXT.md the task stops here: this script prints the agreement
numbers and makes no figure.
Data: data/H2.csv from tests/verifyPolaron H2.
"""
import sys
import numpy as np
import vstyle as vs

M_PERP, M_PAR = 6.3, 0.36

d, meta = vs.read("H2.csv")
print(f"H2 ({vs.provenance(meta)})")


def drift(cfg, E):
    s = d[(d["config"] == cfg) & (d["E_V_cm"] == E)]
    t = s["t_ns"]
    k = len(t) // 2                                     # late half: steady drift
    v, sv = [], []
    for c in ("x_um", "y_um", "z_um"):
        w = 1.0 / np.maximum(s[f"s{c[0]}_um"][k:], 1e-12) ** 2
        coef, cov = np.polyfit(t[k:], s[c][k:], 1, w=np.sqrt(w), cov="unscaled")
        v.append(coef[0] * 1e3); sv.append(np.sqrt(cov[0, 0]) * 1e3)   # um/ns -> m/s
    Ed = np.array([s["Ex"][0], s["Ey"][0], s["Ez"][0]])
    return np.array(v), np.array(sv), Ed


print(f"{'config':8s} {'E':>5s} {'|v| (m/s)':>11s} {'angle(v,E)':>11s} {'ref angle':>10s}")
worst_angle = 0.0
speeds = {}
for cfg in ("par_c", "perp_c", "45deg"):
    for E in (1, 3, 10):
        v, sv, Ed = drift(cfg, E)
        ang = np.degrees(np.arccos(abs(v @ Ed) / np.linalg.norm(v)))
        a = np.array([Ed[0] / M_PERP, Ed[1] / M_PERP, Ed[2] / M_PAR])
        ref = np.degrees(np.arccos(abs(a @ Ed) / np.linalg.norm(a)))
        worst_angle = max(worst_angle, abs(ang - ref))
        speeds[(cfg, E)] = np.linalg.norm(v)
        print(f"{cfg:8s} {E:5d} {np.linalg.norm(v):11.1f} {ang:11.2f} {ref:10.2f}")

print("speed ratio v(E||c)/v(E perp c), reference m_perp/m_par = "
      f"{M_PERP / M_PAR:.1f}:")
for E in (1, 3, 10):
    print(f"  {E:2d} V/cm: {speeds[('par_c', E)] / speeds[('perp_c', E)]:.3f}")
print(f"max |angle - reference angle| = {worst_angle:.1f} deg")
print("DISAGREES with the mass-tensor reference: task stopped, no figure"
      " (docs/NEXT.md rule).")
sys.exit(1)
