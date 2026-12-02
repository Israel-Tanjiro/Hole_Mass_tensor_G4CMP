#!/usr/bin/env python3
"""
Sapphire Polaron Scattering Rates vs Energy - EXACT G4CMP FORMULAS
Using exact parameters from G4CMP implementation
"""

import numpy as np
import matplotlib.pyplot as plt

# ============================================================================
# PHYSICAL CONSTANTS (SI units)
# ============================================================================
hbar = 1.054571817e-34  # J·s
c = 299792458  # m/s
eV_to_J = 1.602176634e-19
m_e = 9.1093837015e-31  # kg
e = 1.602176634e-19  # C
epsilon_0 = 8.8541878128e-12  # F/m
k_B = 1.380649e-23  # J/K
pi = np.pi

# ============================================================================
# EXACT SAPPHIRE PARAMETERS (from G4CMP)
# ============================================================================

# Optical (Fröhlich) - All 6 Sapphire LO modes (Heinz et al. PRL 90, 247401 2003)
# Mode data from G4CMPOpticalScatteringRate.cc
optical_modes = [
    {"name": "Eu-LO1",  "hw_meV": 48.0,   "alpha_F": 0.0261},
    {"name": "Eu-LO2",  "hw_meV": 59.7,   "alpha_F": 0.5203},   # ← Dominant
    {"name": "A2u-LO1", "hw_meV": 63.3,   "alpha_F": 0.0038},
    {"name": "Eu-LO3",  "hw_meV": 78.1,   "alpha_F": 0.0053},
    {"name": "A2u-LO2", "hw_meV": 109.0,  "alpha_F": 0.3526},
    {"name": "Eu-LO4",  "hw_meV": 112.0,  "alpha_F": 0.4521},
]

# Convert to Joules
for mode in optical_modes:
    mode["hw_J"] = mode["hw_meV"] * 1e-3 * eV_to_J

m_eff = 0.30 * m_e  # Effective mass in kg
epsilon_r = 9.30
T = 1.0  # Kelvin (cryogenic)

# Impurity (Conwell-Weisskopf) - from G4CMPImpurityScatteringRate
N_impurity = 1e14 * 1e6  # 1e14 cm⁻³ → m⁻³ = 1e20 m⁻³
E_T = 0.75 * eV_to_J * (0.30 / epsilon_r)  # Screening energy

# Luke (Acoustic) - from G4CMP sapphire parameters
E1_deform = 19.0 * eV_to_J  # Acoustic deformation potential (electron)
rho = 3987.0  # kg/m³ (sapphire density)
c_ac = 11220.0  # m/s (acoustic sound velocity in sapphire)
m_eff_kg = 0.30 * m_e  # Effective mass in kg

# Calculate scattering length l0 from:  l₀ = π·ℏ⁴·ρ / (2·m³·E₁²)
l0 = (pi * hbar**4 * rho) / (2 * m_eff_kg**3 * E1_deform**2)
v_sound = c_ac  # Sound speed (same as c_ac)

# ============================================================================
# ENERGY RANGE
# ============================================================================
E_eV = np.logspace(-2, 1, 500)  # 0.01 eV to 10 eV
E_J = E_eV * eV_to_J

# ============================================================================
# 1. OPTICAL RATE (Fröhlich coupling with Bose-Einstein)
# ============================================================================

def mode_rate(E_J, hw_J, alpha_F, T, hbar, k_B, pi):
    """
    Single optical mode rate (from G4CMPOpticalScatteringRate::ModeRate):
    Γ_mode = π·α_F·ω·F(u)·(1 + n_B)
    where:
      ω = ℏω/ℏ (frequency in 1/time)
      n_B = 1/(exp(ℏω/k_B T) - 1) (Bose-Einstein population)
      F(u) = (2/√u)·ln(√u + √(u-1)) (Callen function, G4CMP formula)
      u = E / (ℏω)
    """
    if E_J <= hw_J or E_J <= 0:
        return 0.0

    u = E_J / hw_J
    if u <= 1.0:
        return 0.0

    omega = hw_J / hbar  # Frequency [1/time]

    # Bose-Einstein population: n_B = 1/(exp(ℏω/k_B T) - 1)
    x = hw_J / (k_B * T)
    if x > 100:
        n_B = 0.0  # Frozen out at low T
    else:
        n_B = 1.0 / (np.exp(x) - 1.0)

    # Callen F function (G4CMP formula): F(u) = (2/√u)·ln(√u + √(u-1))
    sqrt_u = np.sqrt(u)
    sqrt_um1 = np.sqrt(u - 1.0)
    ln_arg = sqrt_u + sqrt_um1
    if ln_arg > 0:
        F_val = (2.0 / sqrt_u) * np.log(ln_arg)
    else:
        F_val = 0.0

    return pi * alpha_F * omega * F_val * (1.0 + n_B)

def optical_rate_total(E_J, modes, T, hbar, k_B, pi):
    """
    Total optical rate = sum over all modes (like G4CMPOpticalScatteringRate::Rate)
    """
    rate_total = 0.0
    for mode in modes:
        rate_total += mode_rate(E_J, mode["hw_J"], mode["alpha_F"], T, hbar, k_B, pi)
    return rate_total

Gamma_opt = np.array([optical_rate_total(E, optical_modes, T, hbar, k_B, pi) for E in E_J])

# ============================================================================
# 2. IMPURITY RATE (Conwell-Weisskopf from G4CMP)
# ============================================================================
def impurity_rate(E_J, N_impurity, m_eff, hbar, E_T):
    """
    Conwell-Weisskopf (from G4CMPImpurityScatteringRate):
    Γ_imp = [4√2·N_I·ℏ²·√E] / [m*^(3/2)·(E + E_T)]

    where E_T = (3/4)·eV·(m*/m_e) / ε_r (screening energy)

    Units check:
    - N_I [1/m³] · ℏ² [J²·s²] · √E [J^(1/2)] / (m^(3/2) [kg^(3/2)] · E [J])
    - = [1/s] ✓
    """
    if E_J <= 0:
        return 1e-20

    prefactor = (4.0 * np.sqrt(2.0) * N_impurity * hbar**2) / (m_eff**1.5)
    sqrt_E = np.sqrt(E_J)
    denominator = E_J + E_T

    return prefactor * sqrt_E / denominator

Gamma_imp = np.array([impurity_rate(E, N_impurity, m_eff, hbar, E_T) for E in E_J])

# ============================================================================
# 3. LUKE RATE (Acoustic phonon emission from G4CMPProcessUtils)
# ============================================================================
def luke_rate(E_J, m_eff, c_ac, c, hbar, l0, v_sound):
    """
    Luke rate (from G4CMPProcessUtils::ChargeCarrierTimeStep):
    Γ = (v_sound / 3l₀) × (M-1)³ / M²
    where M = Mach number = k/k_sound

    Threshold: M > 1 (carrier faster than sound)

    Units check:
    - [m/s] / [m] × [1] / [1] = [1/s] ✓
    """
    k = np.sqrt(2 * m_eff * E_J) / hbar
    gamma_sound = 1.0 / np.sqrt(1.0 - (v_sound/c)**2)
    k_sound = gamma_sound * m_eff * v_sound / hbar

    if k <= k_sound:
        return 1e-20

    M = k / k_sound
    # Gamma = (v_sound / 3l0) * (M-1)^3 / M^2
    prefactor = v_sound / (3.0 * l0)
    return prefactor * ((M - 1.0)**3) / (M**2)

Gamma_luke = np.array([luke_rate(E, m_eff, c_ac, c, hbar, l0, v_sound) for E in E_J])

# ============================================================================
# PLOT
# ============================================================================
fig, ax = plt.subplots(figsize=(14, 9))

ax.loglog(E_eV, Gamma_opt, 'b-', linewidth=3, label='Optical (Fröhlich) - 6 modes summed')
ax.loglog(E_eV, Gamma_imp, 'r-', linewidth=3, label='Impurity (Conwell-Weisskopf) - 1e20 m⁻³')
ax.loglog(E_eV, Gamma_luke, 'g-', linewidth=3, label='Luke (Acoustic) - 11220 m/s')

# Thresholds for each optical mode - VISIBLE!
for i, mode in enumerate(optical_modes):
    hw_eV = mode["hw_meV"] * 1e-3
    if i == 0 or i == 1:  # Highlight first two modes
        ax.axvline(hw_eV, color='b', linestyle='--', linewidth=2.5, alpha=0.7)
    else:
        ax.axvline(hw_eV, color='b', linestyle='--', linewidth=2.5, alpha=0.5)

# Luke threshold - VISIBLE!
gamma_sound = 1.0 / np.sqrt(1.0 - (c_ac/c)**2)
k_sound = gamma_sound * m_eff * c_ac / hbar
E_luke_th = (k_sound * hbar)**2 / (2 * m_eff) / eV_to_J
ax.axvline(E_luke_th, color='g', linestyle='-.', linewidth=2.5, alpha=0.7, label=f'Luke threshold ({E_luke_th*1000:.2f} meV)')

# Add threshold labels
ax.text(0.048, 1e24, 'Eu-LO1\n48 meV', fontsize=9, color='b', ha='center', bbox=dict(boxstyle='round', facecolor='white', alpha=0.7))
ax.text(0.0597, 1e24, 'Eu-LO2\n59.7 meV', fontsize=9, color='b', ha='center', bbox=dict(boxstyle='round', facecolor='white', alpha=0.7))

# Styling
ax.set_xlabel('Energy (eV)', fontsize=15, fontweight='bold')
ax.set_ylabel('Scattering Rate (Hz)', fontsize=15, fontweight='bold')
ax.set_title('Sapphire Polaron Scattering Rates vs Energy - T=1K\n(EXACT G4CMP Formulas)',
             fontsize=16, fontweight='bold')
ax.legend(fontsize=12, loc='upper left', framealpha=0.95)
ax.grid(True, which='both', alpha=0.3, linestyle=':')
ax.set_xlim(0.01, 10)
ax.set_ylim(1e-15, 1e5)

# INCREASE FONTSIZE FOR AXIS NUMBERS!
ax.tick_params(axis='x', labelsize=13)
ax.tick_params(axis='y', labelsize=13)

plt.tight_layout()
plt.savefig('sapphire_scattering_rates.png', dpi=300, bbox_inches='tight')
print("✓ Plot saved to: sapphire_scattering_rates.png")

print(f"\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")
print(f"EXACT G4CMP PARAMETERS - UNITS VERIFIED")
print(f"━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")
print(f"\n1. OPTICAL RATE (Fröhlich) - ALL 6 MODES:")
print(f"   Formula: Γ_total = Σ π·α_F·ω·F(u)·(1+n_B)  [Units: 1/time] ✓")
print(f"   Modes (Heinz et al. PRL 90, 247401 2003):")
for i, mode in enumerate(optical_modes, 1):
    print(f"     {i}. {mode['name']:10s}: ℏω = {mode['hw_meV']:6.1f} meV, α_F = {mode['alpha_F']:.4f}")
print(f"   Callen F: F(u) = (2/√u)·ln(√u + √(u-1))")
print(f"   Temperature: {T} K (cryogenic, phonons frozen)")

print(f"\n2. IMPURITY RATE (Conwell-Weisskopf):")
print(f"   Formula: Γ = [4√2·N_I·ℏ²·√E] / [m*^(3/2)·(E+E_T)]  [Units: 1/time] ✓")
print(f"   N_I = 1e14 cm⁻³ = 1e20 m⁻³")
print(f"   ε_r = 9.30")
print(f"   E_T (screening) = {E_T/eV_to_J*1000:.3f} meV")

print(f"\n3. LUKE RATE (Acoustic from G4CMPProcessUtils):")
print(f"   Formula: Γ = (v_s/3l₀)·(M-1)³/M²  [Units: 1/time] ✓")
print(f"   c_ac = 11220 m/s")
print(f"   E1 (deformation) = 19.0 eV")
print(f"   l₀ = {l0/1e-6:.2f} µm  (calculated from ℏ⁴·ρ formula)")
print(f"   Luke threshold: {E_luke_th*1000:.3f} meV (very low!)")

print(f"\n━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")
print(f"ENERGY DOMAINS:")
print(f"  < 59.7 meV:   Only impurity (optical frozen at 1K)")
print(f"  59.7 meV - 1 eV:  Optical dominates (no E-field)")
print(f"  > 1 eV:   Luke dominates (when E-field active)")
print(f"━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")

plt.show()
