NEXT - thesis verification figures (polaron transport, sapphire)

Branch: night/YYYY-MM-DD off polaron-v10-07. Never push, never delete, never touch other branches. Only the tasks below. No new physics: these tasks only produce data and figures from the code as it is. If a result disagrees with its reference beyond the stated tolerance: do NOT fix physics, record it in LOG.md and stop that task. End with a LOG.md entry (what ran, where the files are, agreement numbers).

Terminology for the thesis: these are VERIFICATION figures (the code reproduces the model: rates, kinematics, conservation laws). VALIDATION against measured charge jumps comes later.

Output conventions (all tasks)
Data: docs/verification/data/<ID>.csv (one header line with units), written by the Geant4 run or the test.
Figures: docs/verification/figures/<ID>.png (and .pdf), made by docs/verification/make_<ID>.py from the CSV only.
Style: axis labels and ticks >= 16 pt, legend >= 13 pt, units on every axis, simulation as points with error bars, reference as a line, a residual/ratio panel under every comparison.
Each script prints the agreement numbers quoted in LOG.md (e.g. chi2/ndf, max |z|, relative error).
Record seeds, Geant4 version (10.7.4 and 11.3.2), commit hash in the CSV header.
Hole mass tensor
H1 - velocity vs momentum direction
Bare holes, self-trapping OFF (test configuration only), isotropic momenta at fixed |p|, no field, one step each.
CSV: theta_p, theta_v (from c = lattice z), |v|. Reference: tan(theta_v) = (m_par/m_perp) tan(theta_p), m_par = 0.36, m_perp = 6.3.
Pass: residuals consistent with zero (rounding level). Shows the light mass along c (tensor order 6.3 6.3 0.36).
H2 - anisotropic drift in a field
Bare holes, self-trapping OFF, field 1-10 V/cm along c, perp to c, and at 45 deg; record drift velocity vector vs time.
CSV: field direction, field, v_drift components. Reference: direction and |v| ratio from the mass tensor (ballistic acceleration a = M^-1 qE between scatterings; state the scattering model used).
Figure: angle between v_drift and E vs field angle; v_par / v_perp vs m_perp / m_par.
Polaron formation
P1 - LO cascade
2000 bare electrons at 9 eV, 20 mK, LO only (as testLOPhononEmission) + the independent Python MC (docs/validation/lo_cascade_compare.py, 20000 e-).
CSV: per electron the (t, E) of every emission; time to conversion.
Figures: E(t) for 10 example electrons (staircase to 48 meV); histogram of time to conversion, Geant4 vs Python (median 0.57 ps).
P2 - LO phonons per mode
Same run. Bar chart Geant4 vs Python with errors: emissions per electron for 48/59.7/63.3/78.1/109/112 meV.
P3 - conversion
Energy at conversion (mean ~23 meV), Geant4 vs Python; check E' = (m/m*) E at conversion (m = 0.25, m* = 0.30).
Hole conversion at creation: number of phonons (~281) and energy carried (9.77 eV) per hole.
P4 - energy conservation
Per-event residual (deposits + NIEL + phonons + polaron/trapped energies - E0) / E0 histograms for P1 and for hole conversion.
Scattering rates
S1 - LO emission rate
Evaluate G4CMPLOPhononRate on an energy grid 48 meV - 10 eV (per mode and total, direction-averaged and unit-weight) vs the analytic multimode formula in Python (Heinz alpha_s, m = 0.25). Ratio panel.
Monte Carlo points: 1/<time between emissions> at 6 energies (fixed-energy electrons, first emission only).
S2 - polaron acoustic (Luke, LA only) emission
E-polarons at 6 energies between 150 ueV and 10 meV: mean distance to first emission vs lambda = v/Gamma (l0_ep = 4.08 um).
Show the threshold 1/2 m* vL^2 = 107 ueV: below it no emission (polaron ballistic).
S3 - Coulomb dynamics and recombination
Fly-by: 80 ueV e-polaron past a trapped +e and -e (basal plane): trajectory, r_min vs Kepler, KE + U vs time.
Capture with Luke on: one trajectory spiralling in (x-y plot), and per-event release vs Egap - E_ST + KE0 + U0 (20 events).
Bound orbit at 10 um with the time limit: radius vs time (constant), recorded as bound pair.
Not in this round

R_cut convergence test (1, 3, 10 r_c, ~5 um) and Shockley-Ramo readout: separate tasks after the figures.