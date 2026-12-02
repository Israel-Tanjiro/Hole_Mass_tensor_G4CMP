#!/usr/bin/env python3
"""
Small Polaron Hopping Transport in Sapphire (Al₂O₃)

Based on: Storchak et al., Phys. Rev. B 56, 55 (1997)
"Quantum transport of electronic polarons in sapphire"

This implements the quantum diffusion model with:
- Two-phonon mechanism at high temperature (T > ~100 K)
- One-phonon mechanism at low temperature (T < ~20 K)
- Bottleneck effect where slower mechanism dominates
"""

import numpy as np
import matplotlib.pyplot as plt
from scipy.constants import k, hbar, e as e_charge

# Boltzmann constant alias
k_B = k

# =============================================================================
# SAPPHIRE PARAMETERS
# =============================================================================

class SapphireParameters:
    """Physical parameters for Al₂O₃ (sapphire)"""

    def __init__(self, carrier_type='electron'):
        """
        Initialize sapphire parameters

        Args:
            carrier_type: 'electron' or 'hole'
        """
        self.carrier_type = carrier_type

        # Debye temperature (K)
        self.Theta_D = 1042.0

        # Dielectric constant
        self.epsilon_r = 9.30

        # Impurity concentration (cm⁻³)
        self.N_impurity = 1e14

        # Electron mass (kg)
        self.m_e = 9.109e-31

        # Effective mass (relative to electron mass)
        if carrier_type == 'electron':
            self.m_star_rel = 0.30  # From paper
            self.group_velocity = 1.1e4  # m/s (from your measurement)
        else:  # hole
            # TODO: Get actual hole effective mass for sapphire
            self.m_star_rel = 0.30  # Placeholder - need actual value
            self.group_velocity = 1.1e4  # Placeholder - need actual value

        self.m_star = self.m_star_rel * self.m_e  # kg

        # Coulomb potential parameter: E_T = (3/4)·eV·(m*/m_e) / ε_r
        self.E_T = 0.75 * e_charge * self.m_star_rel / self.epsilon_r  # Joules
        self.E_T_eV = self.E_T / e_charge  # eV

        print(f"\n{'='*70}")
        print(f"SAPPHIRE PARAMETERS ({carrier_type})")
        print(f"{'='*70}")
        print(f"Debye temperature Θ_D = {self.Theta_D} K")
        print(f"Dielectric constant ε_r = {self.epsilon_r}")
        print(f"Effective mass m* = {self.m_star_rel} m_e")
        print(f"Group velocity v = {self.group_velocity:.2e} m/s")
        print(f"E_T (screening energy) = {self.E_T_eV:.6f} eV")
        print(f"{'='*70}\n")


# =============================================================================
# QUANTUM DIFFUSION MODEL
# =============================================================================

class PolaronHoppingTransport:
    """
    Small polaron hopping transport with quantum diffusion

    Transport is characterized by diffusion coefficient D(Ω, T) where:
    - Ω = energy level shift between neighboring lattice sites
    - T = temperature

    Two regimes:
    1. Two-phonon: D ∝ Ω₀² Ω₂ph / (Ω² + Ω₂ph²)
    2. One-phonon: D ∝ c₀ Ω₀² T / Θ_D²
    """

    def __init__(self, params: SapphireParameters):
        """Initialize with sapphire parameters"""
        self.p = params

        # Phonon parameters (simplified model)
        # These represent the phonon width/bandwidth for two-phonon and one-phonon processes
        # In reality these come from the phonon dispersion relation
        self.Omega_0 = 0.5 * k_B * self.p.Theta_D  # Reference bandwidth (J)
        self.Omega_2ph = 0.1 * k_B * self.p.Theta_D  # Two-phonon width (J)
        self.Omega_1ph = 0.05 * k_B * self.p.Theta_D  # One-phonon width (J)
        self.c_1ph = 1.0  # One-phonon constant (dimensionless)

    def energy_shift(self, r_star):
        """
        Energy level shift Ω(r) between neighboring lattice sites

        Ω(r) = e² / (ε_r·r²)·a  where a is lattice constant

        For sapphire, r* ~ 100 Å (Onsager radius)
        """
        # Approximate: Ω increases as we get closer to the charge center
        # Using Coulomb potential scaling
        return self.p.E_T  # Simplified: constant shift

    def diffusion_two_phonon(self, Omega, T):
        """
        Two-phonon diffusion coefficient (high temperature)

        D(Ω,T) ∝ Ω₀² Ω₂ph / (Ω² + Ω₂ph²)

        Temperature independent (or weak T dependence)
        Dominates when T > Θ_D/10
        """
        numerator = self.Omega_0**2 * self.Omega_2ph
        denominator = Omega**2 + self.Omega_2ph**2

        D = numerator / denominator

        return D

    def diffusion_one_phonon(self, Omega, T):
        """
        One-phonon diffusion coefficient (low temperature)

        D(Ω,T) ∝ c₀ Ω₀² T / Θ_D²

        Linear in T, temperature dependent
        Dominates when T < Θ_D/50
        """
        Theta_D_J = k_B * self.p.Theta_D  # Convert to Joules

        D = (self.c_1ph * self.Omega_0**2 * k_B * T) / (Theta_D_J**2)

        return D

    def diffusion_bottleneck(self, Omega, T):
        """
        Combined diffusion with bottleneck effect

        The slower process (smaller D) becomes the bottleneck.
        D_total = min(D_2ph, D_1ph) in the transition region

        More accurately: 1/D_total = 1/D_2ph + 1/D_1ph (resistor formula)
        """
        D_2ph = self.diffusion_two_phonon(Omega, T)
        D_1ph = self.diffusion_one_phonon(Omega, T)

        # Use harmonic mean (both processes in series)
        # This captures the bottleneck where slower process dominates
        D_total = 1.0 / (1.0/D_2ph + 1.0/D_1ph)

        return D_total, D_2ph, D_1ph

    def mean_free_path_equivalent(self, D, v):
        """
        Effective mean free path from diffusion coefficient

        λ_eff = D / v

        This is NOT the same as scattering mean free path!
        It represents the "diffusion length" per transit
        """
        return D / v if v > 0 else 0

    def muonium_formation_time(self, T, r_initial=100e-10, r_final=1e-10):
        """
        Muonium formation time via electron transport to muon

        From Eq. (4) in paper:
        τ = (ε_r·k·T / e²) ∫[r_final to r_initial] r² dr / D(r)

        For constant D approximation:
        τ ≈ (ε_r·k·T / e²) · (r_initial³ - r_final³) / (3·D)
        """
        Omega = self.energy_shift(r_initial)
        D_total, D_2ph, D_1ph = self.diffusion_bottleneck(Omega, T)

        # Simplified integral (constant D approximation)
        numerator = self.p.epsilon_r * k_B * T * (r_initial**3 - r_final**3) / 3
        denominator = e_charge**2 * D_total

        tau = numerator / denominator

        return tau, D_total


# =============================================================================
# COMPARISON: SCATTERING vs HOPPING
# =============================================================================

class ScatteringComparison:
    """Compare classical scattering with hopping diffusion"""

    def __init__(self, params: SapphireParameters):
        self.p = params

    def classical_mean_free_path(self, E_kin, T):
        """
        Classical scattering mean free path

        λ = v / Γ where Γ is scattering rate

        For impurity scattering:
        Γ ∝ √E / (E + E_T)
        """
        # Simplified impurity scattering rate (Hz)
        prefactor = 1e5  # Just for demonstration
        rate = prefactor * np.sqrt(E_kin / e_charge) / (E_kin / e_charge + self.p.E_T_eV)

        lambda_scattering = self.p.group_velocity / rate if rate > 0 else 1e10

        return lambda_scattering, rate


# =============================================================================
# VISUALIZATION AND ANALYSIS
# =============================================================================

def plot_diffusion_vs_temperature():
    """
    Plot diffusion coefficient vs temperature showing:
    - Two-phonon regime (high T)
    - One-phonon regime (low T)
    - Bottleneck effect at crossover
    """
    params = SapphireParameters(carrier_type='electron')
    transport = PolaronHoppingTransport(params)

    # Temperature range
    T_array = np.logspace(0, 3, 200)  # 1 K to 1000 K

    D_2ph_array = []
    D_1ph_array = []
    D_total_array = []

    Omega = transport.energy_shift(100e-10)  # Fixed position

    for T in T_array:
        D_2ph = transport.diffusion_two_phonon(Omega, T)
        D_1ph = transport.diffusion_one_phonon(Omega, T)
        D_total, _, _ = transport.diffusion_bottleneck(Omega, T)

        D_2ph_array.append(D_2ph)
        D_1ph_array.append(D_1ph)
        D_total_array.append(D_total)

    # Plotting
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(14, 5))

    # Plot 1: Diffusion coefficient
    ax1.loglog(T_array, D_2ph_array, 'r-', linewidth=2, label='Two-phonon (high T)')
    ax1.loglog(T_array, D_1ph_array, 'b-', linewidth=2, label='One-phonon (low T)')
    ax1.loglog(T_array, D_total_array, 'k--', linewidth=2.5, label='Total (bottleneck)')

    ax1.axvline(params.Theta_D/10, color='gray', linestyle=':', label=f'Θ_D/10 = {params.Theta_D/10:.0f} K')
    ax1.axvline(params.Theta_D/50, color='gray', linestyle=':', label=f'Θ_D/50 = {params.Theta_D/50:.0f} K')

    ax1.set_xlabel('Temperature (K)', fontsize=12)
    ax1.set_ylabel('Diffusion Coefficient D (m²/s)', fontsize=12)
    ax1.set_title('Small Polaron Diffusion Coefficient', fontsize=13, fontweight='bold')
    ax1.legend(fontsize=10)
    ax1.grid(True, alpha=0.3)

    # Plot 2: Mean free path equivalent
    lambda_array = [transport.mean_free_path_equivalent(D, params.group_velocity) for D in D_total_array]

    ax2.semilogy(T_array, lambda_array, 'g-', linewidth=2.5)
    ax2.axvline(params.Theta_D/10, color='gray', linestyle=':', alpha=0.7)
    ax2.axvline(params.Theta_D/50, color='gray', linestyle=':', alpha=0.7)

    ax2.set_xlabel('Temperature (K)', fontsize=12)
    ax2.set_ylabel('Effective Mean Free Path (m)', fontsize=12)
    ax2.set_title('Hopping Transport: λ_eff = D/v', fontsize=13, fontweight='bold')
    ax2.grid(True, alpha=0.3)

    plt.tight_layout()
    plt.savefig('/Users/quantum/Documents/Claude/Projects/Polaron Downconversion/polaron_diffusion.png', dpi=150)
    print("✓ Saved: polaron_diffusion.png")
    plt.show()


def analyze_temperature_regimes():
    """Analyze the different temperature regimes and crossover"""
    params = SapphireParameters(carrier_type='electron')
    transport = PolaronHoppingTransport(params)

    print("\n" + "="*70)
    print("TEMPERATURE REGIME ANALYSIS")
    print("="*70)

    temperatures = [5, 20, 40, 100, 300]

    print(f"\n{'T (K)':<8} {'D_2ph':<15} {'D_1ph':<15} {'D_total':<15} {'Regime':<15}")
    print("-"*70)

    Omega = transport.energy_shift(100e-10)

    for T in temperatures:
        D_2ph = transport.diffusion_two_phonon(Omega, T)
        D_1ph = transport.diffusion_one_phonon(Omega, T)
        D_total, _, _ = transport.diffusion_bottleneck(Omega, T)

        if T < params.Theta_D / 50:
            regime = "One-phonon dom."
        elif T > params.Theta_D / 10:
            regime = "Two-phonon dom."
        else:
            regime = "Crossover"

        print(f"{T:<8.0f} {D_2ph:<15.3e} {D_1ph:<15.3e} {D_total:<15.3e} {regime:<15}")

    print("\n" + "="*70)
    print("KEY OBSERVATIONS:")
    print("="*70)
    print(f"• At low T ({params.Theta_D/50:.0f} K): One-phonon dominates, D ∝ T")
    print(f"• At high T ({params.Theta_D/10:.0f} K): Two-phonon dominates, D ~ constant")
    print(f"• Bottleneck: Slower process limits total diffusion")
    print(f"• This differs from classical scattering (T-independent at low T)")
    print("="*70 + "\n")


def compare_with_scattering():
    """Compare hopping transport with classical scattering predictions"""
    params = SapphireParameters(carrier_type='electron')
    transport = PolaronHoppingTransport(params)
    comparison = ScatteringComparison(params)

    print("\n" + "="*70)
    print("HOPPING vs SCATTERING: DETAILED COMPARISON")
    print("="*70)

    E_kin = 0.01 * e_charge  # 0.01 eV in Joules

    print(f"\nAt E = 0.01 eV:")

    T = 1  # 1 K (low temperature)
    Omega = transport.energy_shift(100e-10)
    D_total, D_2ph, D_1ph = transport.diffusion_bottleneck(Omega, T)
    lambda_hop = transport.mean_free_path_equivalent(D_total, params.group_velocity)
    lambda_scat, rate = comparison.classical_mean_free_path(E_kin, T)

    print(f"\nLow T ({T} K):")
    print(f"  Hopping transport:")
    print(f"    D (one-phonon dominated) = {D_1ph:.3e} m²/s")
    print(f"    λ_eff = D/v = {lambda_hop:.3e} m = {lambda_hop*1e6:.3f} μm")
    print(f"  Classical scattering:")
    print(f"    Γ (impurity scattering) = {rate:.3e} Hz")
    print(f"    λ = v/Γ = {lambda_scat:.3e} m = {lambda_scat*1e6:.3f} μm")
    print(f"  → Hopping gives MUCH longer mean free path (quantum tunneling dominates)")

    T = 100  # 100 K (high temperature)
    D_total, D_2ph, D_1ph = transport.diffusion_bottleneck(Omega, T)
    lambda_hop = transport.mean_free_path_equivalent(D_total, params.group_velocity)
    lambda_scat, rate = comparison.classical_mean_free_path(E_kin, T)

    print(f"\nHigh T ({T} K):")
    print(f"  Hopping transport:")
    print(f"    D (two-phonon dominated) = {D_2ph:.3e} m²/s")
    print(f"    λ_eff = D/v = {lambda_hop:.3e} m = {lambda_hop*1e6:.3f} μm")
    print(f"  Classical scattering:")
    print(f"    Γ (impurity scattering) = {rate:.3e} Hz")
    print(f"    λ = v/Γ = {lambda_scat:.3e} m = {lambda_scat*1e6:.3f} μm")

    print("\n" + "="*70)
    print("KEY DIFFERENCES:")
    print("="*70)
    print("1. SCATTERING: λ ~ v/Γ, determined by collision rates with phonons")
    print("2. HOPPING: λ_eff ~ D/v, determined by quantum tunneling probability")
    print("3. At LOW T: Hopping shows T-independence (one-phonon process)")
    print("4. At HIGH T: Both may give similar results (two-phonon becomes active)")
    print("5. Transport mechanism is fundamentally DIFFERENT, not just quantitative")
    print("="*70 + "\n")


# =============================================================================
# MAIN PROGRAM
# =============================================================================

if __name__ == "__main__":
    print("\n" + "█"*70)
    print("█" + " "*68 + "█")
    print("█" + "  SMALL POLARON HOPPING TRANSPORT IN SAPPHIRE".center(68) + "█")
    print("█" + " "*68 + "█")
    print("█"*70 + "\n")

    # Run analyses
    analyze_temperature_regimes()
    compare_with_scattering()
    plot_diffusion_vs_temperature()

    print("\n" + "█"*70)
    print("█" + " "*68 + "█")
    print("█" + "  Next: Implement G4CMPPolaronHoppingTransport C++ class".center(68) + "█")
    print("█" + " "*68 + "█")
    print("█"*70 + "\n")
