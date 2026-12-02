# Luke Scattering Physics - Key Equations for Verification

## Overview
Luke scattering is **Cerenkov-like phonon emission** from charge carriers accelerated in an electric field. It dominates at **HIGH ENERGY** (when E-field accelerates carriers).

---

## 1. THRESHOLD CONDITION (Cerenkov Cone)

**Sound speed threshold:**
```
k_sound = (γ_sound / ℏ) × m* × v_sound
where: γ_sound = 1 / √(1 - v_sound²/c²)
```

**Emission only possible if:**
```
k_mag > k_sound    [carrier momentum exceeds sound momentum]
```

**Cerenkov cone angle:**
```
θ_cone = arccos(k_sound / k_mag)
```

This is the **CRITICAL threshold** for Luke activation!

---

## 2. PHONON EMISSION (Energy-Momentum Conservation)

**Phonon wavevector:**
```
q = 2(k_mag × cos(θ_phonon) - k_sound)
```

**Phonon energy:**
```
E_phonon = v_sound × |q|
```

**Recoil energy (carrier loses):**
```
E_recoil = E_initial - E_phonon
```

---

## 3. SCATTERING RATE (Energy-Dependent)

Luke rate depends on:
- **Carrier energy E** (higher E → more scattering)
- **Electric field** (accelerates carrier, increases probability)
- **Acoustic phonon density** of states

**General form:**
```
Γ_Luke(E) ∝ E^n    [where n depends on dimensionality and E-field]
```

At high E: **Luke dominates over IntraValley**

---

## 4. COMPETITION: Which Scattering Dominates?

| Mechanism | Dominates At | Rate Behavior |
|-----------|-------------|---------------|
| **IntraValley (Optical)** | Low E, no E-field | ~constant at low T |
| **IntraValley (Impurity)** | Low E, elastic | Very small (negligible) |
| **Luke (Acoustic)** | **HIGH E + E-field** | **E-dependent (≈ E^1 to E^(3/2))** |

**Expected behavior after E-field activation:**
```
No E-field:    E = 500 meV → IntraValley only → loses 59.7 meV per scatter
With E-field:  E = 500 meV → Luke accelerates → gains energy faster than losses → DYNAMIC EQUILIBRIUM
```

---

## 5. HOW TO VERIFY LUKE IS WORKING

**Check in simulation output:**

1. **Before E-field (IntraValley only):**
   ```
   Energy: 500 meV → 440 meV → 380 meV → ...  (continuous decrease)
   Γ_Luke should be ZERO or very small
   ```

2. **After E-field activated:**
   ```
   Step 1: E = 500 meV
   Step 2: E = 520 meV  ← INCREASED! (Luke adds energy faster than losses)
   Step 3: E = 530 meV  ← STILL INCREASING
   Step N: E = steady state (equilibrium between Luke gain and IntraValley loss)
   ```

3. **Key indicators:**
   - ✓ MFP suddenly **decreases** (more scattering at high E)
   - ✓ Phonon **secondary particles** created (check output for phonon count)
   - ✓ Energy **increases** with E-field (not continuously decreases)
   - ✓ Scattering rate **climbs** with energy

---

## 6. CRITICAL PARAMETERS TO WATCH

```
k_mag vs k_sound:        [Threshold crossing]
E_initial vs E_phonon:   [Energy balance]
θ_phonon vs θ_cone:      [Angular constraint]
E_field:                 [Acceleration strength]
```

---

## 7. DOMINANCE CROSSOVER

As **energy increases** with E-field:

```
Low E (< 0.1 eV):   IntraValley Optical ✓✓✓
                    Luke Acoustic ✗

Medium E (0.1-1 eV):  IntraValley Optical ✓
                      Luke Acoustic ✓ (starting to compete)

High E (> 1 eV):      IntraValley Optical ✓
                      Luke Acoustic ✓✓✓ (dominates due to E-dependence)
```

---

## Summary: What to Look For Tomorrow

When you activate Luke + E-field:

1. **Energy should NOT monotonically decrease** ← Big change!
2. **Look for energy oscillations/plateau** ← Competition between gain/loss
3. **Phonon creation should increase** ← Check secondary particle count
4. **Scattering rates should jump** ← Especially at high energies
5. **Mean free path should shrink** ← More frequent collisions at high E

---

## References

From G4CMPLukeScattering.cc:
- Line 177-178: k_sound calculation
- Line 220: MakePhononTheta sampling
- Line 222: q = 2(k_mag×cos(θ)-k_sound)
- Line 230: Cerenkov cone constraint

Key paper: Noah Kurinsky's thesis (Section 2.4.2 on Luke scattering)
