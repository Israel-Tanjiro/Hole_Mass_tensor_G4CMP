#!/usr/bin/env python3
"""Independent Monte Carlo of the LO-phonon emission cascade in sapphire,
compared with the Geant4 run of tests/testLOPhononEmission.

Model (written from docs/DECISIONS.md, not from the C++):
  - bare electron, isotropic relativistic band, m* = 0.25 m_e
  - six LO modes (Heinz et al. x sqrt(0.25)); per-mode emission rate
      Gamma_s = alpha_s w_s F(E/hbar w_s),  F(u) = (2/sqrt u) acosh(sqrt u)
    (T = 20 mK: N_s = 0, no absorption)
  - waiting time exponential with the unit-weight total rate
  - mode by rate share; |q| log-uniform in [p - p', p + p']; azimuth uniform
  - accept with cos^2(theta_q) (E || c) or sin^2(theta_q) (E perp c), c = z
  - stop when E < 48 meV x (1 + 1e-6) (conversion to polaron; the tolerance
    covers mode-energy coincidences such as 111.3 - 63.3 = 48.0 meV)
Initial state as in the test: E = 9 eV, direction (0.3, 0.4, 0.866).

Usage:
  testLOPhononEmission -n 2000 -o lo_g4.csv
  python3 lo_cascade_compare.py lo_g4.csv [N_python]
Exit status 0 if every compared mean agrees within 4 combined standard errors.
"""
import sys
import numpy as np

HBAR_EVS = 6.582119569e-16          # hbar [eV s]
MEC2 = 510998.95                    # m_e c^2 [eV]
MC2 = 0.25 * MEC2                   # band mass m* c^2 [eV]

MODES = [  # hbar w [eV], alpha_s, parallel to c
    (0.0480, 0.017, False),
    (0.0597, 0.068, False),
    (0.0633, 0.140, True),
    (0.0781, 0.006, False),
    (0.1090, 1.025, True),
    (0.1120, 1.145, False),
]
HW = np.array([m[0] for m in MODES])
ALPHA = np.array([m[1] for m in MODES])
PAR = np.array([m[2] for m in MODES])
OMEGA = HW / HBAR_EVS               # [1/s]
E_STOP = 0.048 * (1.0 + 1e-6)


def F(u):
    out = np.zeros_like(u)
    ok = u > 1.0
    su = np.sqrt(u[ok])
    out[ok] = 2.0 * np.arccosh(su) / su
    return out


def p_of_E(E):                      # momentum x c [eV], relativistic
    return np.sqrt(E * E + 2.0 * E * MC2)


def rotate_about(v, axis, angle):   # Rodrigues
    axis = axis / np.linalg.norm(axis)
    return (v * np.cos(angle) + np.cross(axis, v) * np.sin(angle)
            + axis * np.dot(axis, v) * (1.0 - np.cos(angle)))


def orthogonal(v):                  # CLHEP Hep3Vector::orthogonal()
    x, y, z = abs(v[0]), abs(v[1]), abs(v[2])
    if x < y:
        return np.array([0.0, v[2], -v[1]]) if x < z else np.array([v[1], -v[0], 0.0])
    return np.array([-v[2], 0.0, v[0]]) if y < z else np.array([v[1], -v[0], 0.0])


def cascade(rng, E0=9.0, d0=(0.3, 0.4, 0.866)):
    E = E0
    d = np.array(d0, float); d /= np.linalg.norm(d)
    p = p_of_E(E) * d
    t = 0.0
    counts = np.zeros(6, int)
    attempts = 0
    while E >= E_STOP:
        rates = ALPHA * OMEGA * F(E / HW)
        total = rates.sum()
        t += rng.exponential(1.0 / total)
        attempts += 1
        s = rng.choice(6, p=rates / total)
        Ef = E - HW[s]
        pin, pout = np.linalg.norm(p), p_of_E(Ef)
        qmin, qmax = pin - pout, pin + pout
        q = qmin * (qmax / qmin) ** rng.random()
        cosT = np.clip((pin**2 + pout**2 - q**2) / (2 * pin * pout), -1, 1)
        phi = 2 * np.pi * rng.random()
        pdir = p / pin
        pf = rotate_about(pdir, orthogonal(pdir), np.arccos(cosT))
        pf = rotate_about(pf, pdir, phi) * pout
        qv = p - pf
        c2 = qv[2] ** 2 / qv.dot(qv)
        w = c2 if PAR[s] else 1.0 - c2
        if rng.random() >= w:
            continue                    # thinning: rejected
        counts[s] += 1
        p, E = pf, Ef
    return counts, t, E, attempts


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    g4 = np.genfromtxt(sys.argv[1], delimiter=",", names=True)
    npy = int(sys.argv[2]) if len(sys.argv) > 2 else 20000

    rng = np.random.default_rng(20261202)
    res = [cascade(rng) for _ in range(npy)]
    C = np.array([r[0] for r in res]); T = np.array([r[1] for r in res])
    Ec = np.array([r[2] for r in res]); A = np.array([r[3] for r in res])

    g4C = np.vstack([g4[n] for n in g4.dtype.names[1:7]]).T
    g4T = g4["t_conv_ps"] * 1e-12
    g4E = g4["E_conv_meV"] * 1e-3

    rows = []
    labels = ["48", "59.7", "63.3", "78.1", "109", "112"]
    for i, lab in enumerate(labels):
        rows.append((f"emissions, {lab} meV mode", g4C[:, i], C[:, i]))
    rows.append(("emissions, total", g4C.sum(1), C.sum(1)))
    rows.append(("time to < 48 meV [ps]", g4T * 1e12, T * 1e12))
    rows.append(("energy at conversion [meV]", g4E * 1e3, Ec * 1e3))

    print(f"Geant4: {len(g4)} electrons; Python: {npy} electrons;"
          f" Python acceptance {C.sum() / A.sum():.4f}")
    print(f"{'quantity':30s} {'Geant4':>16s} {'Python':>16s} {'z':>7s}")
    worst = 0.0
    for name, a, b in rows:
        ma, mb = a.mean(), b.mean()
        se = np.sqrt(a.var(ddof=1) / len(a) + b.var(ddof=1) / len(b))
        z = (ma - mb) / se if se > 0 else 0.0
        worst = max(worst, abs(z))
        print(f"{name:30s} {ma:9.4f}±{a.std(ddof=1)/np.sqrt(len(a)):6.4f}"
              f" {mb:9.4f}±{b.std(ddof=1)/np.sqrt(len(b)):6.4f} {z:7.2f}")
    print(f"{'time percentiles [ps]':30s} {'Geant4':>16s} {'Python':>16s}")
    for q in (50, 90, 99):
        print(f"{'  p' + str(q):30s} {np.percentile(g4T * 1e12, q):16.4f}"
              f" {np.percentile(T * 1e12, q):16.4f}")
    print(f"{'  max':30s} {g4T.max() * 1e12:16.4f} {T.max() * 1e12:16.4f}")
    ok = worst < 4.0
    print(f"max |z| = {worst:.2f} -> {'AGREE' if ok else 'DISAGREE'} (threshold 4)")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
