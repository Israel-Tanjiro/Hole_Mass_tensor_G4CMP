# Archived notes (copied unchanged from `Claude/Projects/Polaron Downconversion`, 2026-12-01)

Working notes and code drafts from earlier sessions. Several files exist in several versions (`_OLD`, `_UPDATED`, `_2`): the repository branches are the reference for code; these notes are kept for history. Sorted by date; title = first line of the file.

| Date | Kind | File | Title |
|---|---|---|---|
| 2026-05-26 | code | `G4CMPLOPhononEmission.cc` |  |
| 2026-05-26 | code | `G4CMPLOPhononEmission.hh` |  |
| 2026-05-26 | code | `G4CMPLOPhononEmissionRate.cc` |  |
| 2026-05-26 | code | `G4CMPLOPhononEmissionRate.hh` |  |
| 2026-05-26 | code | `G4CMPPolaronGeneration.cc` |  |
| 2026-05-26 | code | `G4CMPPolaronGeneration.hh` |  |
| 2026-05-26 | code | `G4CMPPolaronGenerationRate.cc` |  |
| 2026-05-26 | code | `G4CMPPolaronGenerationRate.hh` |  |
| 2026-05-26 | code | `G4PhononPolaronGeneration.cc` |  |
| 2026-05-26 | code | `G4PhononPolaronGeneration.hh` |  |
| 2026-05-26 | code | `USAGE_EXAMPLE.cc` |  |
| 2026-05-26 | note | `ARCHITECTURE_SUMMARY.md` | Polaron Generation Architecture Summary |
| 2026-05-26 | note | `IMPLEMENTATION_GUIDE.md` | Polaron Generation from Phonon Downconversion |
| 2026-05-26 | note | `README.md` | Polaron Downconversion Module for G4CMP |
| 2026-05-27 | code | `G4CMPBareToPolaron.cc` |  |
| 2026-05-27 | code | `G4CMPBareToPolaron.hh` |  |
| 2026-05-27 | document | `Polaron_Downconversion_Implementation_Guide.docx` |  |
| 2026-05-27 | note | `BUILD_INSTRUCTIONS.md` | Build Instructions After BareToPolaron Fix |
| 2026-05-27 | note | `CODE_CHANGES_SUMMARY.md` | Exact Code Changes for BareToPolaron Fix |
| 2026-05-27 | note | `POLARON_CASCADE_INTEGRATION_GUIDE.md` | Polaron Downconversion Cascade Integration Guide |
| 2026-05-27 | note | `POLARON_CONVERSION_FIX.md` | G4CMPBareToPolaron Class Inheritance Fix |
| 2026-05-27 | note | `PROJECT_SUMMARY_POLARON_CASCADE.md` | Polaron Downconversion Cascade — Project Summary |
| 2026-06-02 | code | `G4CMPPolaronScattering.hh` |  |
| 2026-06-02 | code | `G4CMPPolaronScatteringKinematics.cc` |  |
| 2026-06-02 | code | `G4CMPPolaronScatteringKinematics.hh` |  |
| 2026-06-02 | figure | `polaron_scattering_options_comparison.png` |  |
| 2026-06-02 | figure | `scattering_rates_plot.png` |  |
| 2026-06-02 | note | `COMPILATION_FIXES.md` | Compilation Fixes |
| 2026-06-02 | note | `FINAL_FIXES_SUMMARY.md` | Final Compilation Fixes - eV Units & Member Order |
| 2026-06-02 | note | `INTEGRATION_CHECKLIST.md` | Polaron Scattering Integration Checklist |
| 2026-06-02 | note | `PHASE1_IMPLEMENTATION_COMPLETE.md` | Phase 1 Implementation Complete |
| 2026-06-02 | note | `POLARON_FORMATION_vs_SCATTERING_ANALYSIS.md` | Polaron Formation vs. Scattering: Complete Analysis |
| 2026-06-02 | note | `POLARON_SCATTERING_INTEGRATION_QUICK_GUIDE.md` | Polaron Scattering Integration — Quick Reference |
| 2026-06-02 | note | `POLARON_SCATTERING_PHYSICS_DISCUSSION.md` | Polaron Scattering Physics: Generalized Framework for Implementation |
| 2026-06-02 | note | `POLARON_SCATTERING_RATES_EQUATIONS.md` | Polaron Scattering Rates — Physics Equations & Implementation |
| 2026-06-02 | note | `SCATTERING_IMPLEMENTATION_PLAN.md` | Polaron Scattering Implementation Plan |
| 2026-06-02 | note | `SCATTERING_MODELS_ANALYSIS.md` | Scattering Rate Models — Analysis from Python Programs |
| 2026-06-02 | script | `compare_scattering_options.py` |  |
| 2026-06-02 | script | `plot_scattering_rates.py` |  |
| 2026-06-03 | code | `G4CMPPolaronScattering.cc` |  |
| 2026-06-03 | figure | `polaron_diffusion.png` |  |
| 2026-06-03 | note | `DEBUG_POLARON_STEPS.md` | Polaron Step Debugging Guide |
| 2026-06-03 | note | `VALIDATION_PLAN.md` | Polaron Hopping Transport: Comprehensive Validation Plan |
| 2026-06-03 | script | `polaron_hopping_transport.py` |  |
| 2026-06-03 | slides | `Polaron_Transport_Presentation.pptx` |  |
| 2026-06-08 | code | `G4CMPPolaronFormation.cc` |  |
| 2026-06-08 | code | `G4CMPPolaronFormation.hh` |  |
| 2026-06-08 | code | `G4CMPPolaronFormation_OLD.cc` |  |
| 2026-06-08 | code | `G4CMPPolaronFormation_OLD.hh` |  |
| 2026-06-08 | code | `G4CMPPolaronFormation_UPDATED.cc` |  |
| 2026-06-08 | code | `G4CMPPolaronFormation_UPDATED.hh` |  |
| 2026-06-08 | code | `G4CMPPolaronMessenger.cc` |  |
| 2026-06-08 | code | `G4CMPPolaronMessenger.hh` |  |
| 2026-06-08 | code | `G4CMPScatteringRateInterface.cc` |  |
| 2026-06-08 | code | `G4CMPScatteringRateInterface.hh` |  |
| 2026-06-08 | macro | `test_polaron_complete.mac` |  |
| 2026-06-08 | note | `ANALYSIS_OLD_CODE.md` | Critical Findings from Old Code Review |
| 2026-06-08 | note | `DELIVERY_CHECKLIST.txt` | ╔══════════════════════════════════════════════════════════════════════════════╗ |
| 2026-06-08 | note | `DELIVERY_SUMMARY_JUNE_2026.md` | Delivery Summary - June 8, 2026 Update |
| 2026-06-08 | note | `EQUATIONS_AND_CONSTANTS.md` | Polaron Physics: Equations and Constants |
| 2026-06-08 | note | `IMPLEMENTATION_GUIDE_UPDATED.md` | Polaron Formation Implementation Guide (Updated June 2026) |
| 2026-06-08 | note | `IMPLEMENTATION_SUMMARY.md` | Polaron Formation Implementation - Complete Summary |
| 2026-06-08 | note | `INTEGRATION_GUIDE.md` | G4CMP Polaron Formation Integration Guide |
| 2026-06-08 | note | `MACRO_COMMAND_GUIDE.md` | G4CMP Macro Command System for Polaron Formation |
| 2026-06-08 | note | `METHODS_TO_ADD_TO_PROCESS.md` | Methods to Add to G4CMPPolaronFormation |
| 2026-06-08 | note | `PHYSICS_VALIDATION_UPDATED.md` | Polaron Formation Physics Validation (Updated June 2026) |
| 2026-06-08 | note | `QUICK_REFERENCE_CHANGES.md` | Quick Reference: What Changed (June 2026 Update) |
| 2026-06-08 | note | `README_NEW_IMPLEMENTATION.md` | Polaron Formation Implementation - Quick Start Index |
| 2026-06-08 | note | `READY_TO_TEST.md` | Ready to Test: Polaron Scattering Implementation ✓ |
| 2026-06-08 | note | `SCATTERING_RATE_COMPARISON.md` | Polaron vs Bare Carrier Scattering Rate Comparison |
| 2026-06-08 | script | `build_polaron.sh` |  |
| 2026-06-09 | figure | `sapphire_scattering_rates.png` |  |
| 2026-06-09 | note | `BARETOPOLARON_NEW_VERIFICATION.md` | BareToPolaron New Implementation - Verification Guide |
| 2026-06-09 | note | `CODE_COMPARISON.md` | Code Comparison: What Changed in PostStepDoIt |
| 2026-06-09 | note | `CRITICAL_ISSUE_FOUND.md` | 🚨 CRITICAL ISSUE FOUND: Scattering Rate is 10^9x TOO LARGE |
| 2026-06-09 | note | `DEBUG_GUIDE.md` | Debug Output Guide for IntraValley Scattering |
| 2026-06-09 | note | `DEBUG_SUMMARY.md` | Debug Output Added ✓ |
| 2026-06-09 | note | `ENERGY_UPDATE_FIX.md` | Critical Fix: Polaron Energy Update Not Persisting |
| 2026-06-09 | note | `FIX_EXPLANATION.md` | The Real Problem and Fix ✓ |
| 2026-06-09 | note | `G4CMP_UNIT_VERIFICATION.md` | G4CMP Scattering Rate Units Verification |
| 2026-06-09 | note | `IMPURITY_SCATTERING_FIX_SUMMARY.md` | Critical Fixes: Impurity Scattering Rate |
| 2026-06-09 | note | `LUKE_SCATTERING_PHYSICS.md` | Luke Scattering Physics - Key Equations for Verification |
| 2026-06-09 | note | `LUKE_TESTING_CONFIGURATION.md` | Luke Scattering Testing Configuration |
| 2026-06-09 | note | `OPTICAL_MODES_UPDATE.md` | Python Script Update: All 6 Optical Modes Included |
| 2026-06-09 | note | `POLARON_PHYSICS_COMPARISON.txt` | ================================================================================ |
| 2026-06-09 | note | `POLARON_THERMALIZATION_IMPLEMENTATION.md` | Polaron Thermalization Implementation for Low-T Cryogenic Simulations |
| 2026-06-09 | note | `PYTHON_vs_CPP_COMPARISON.md` | Python vs C++ Implementation Comparison |
| 2026-06-09 | note | `README_POLARON_NEW.md` | G4CMPBareToPolaron_new.cc - Implementation Summary |
| 2026-06-09 | note | `TESTING_CHECKLIST.md` | BareToPolaron_new.cc - Testing Checklist |
| 2026-06-09 | note | `UNIT_CONVERSION_FIX.md` | Unit Conversion Fix - Using Reference Code ✓ |
| 2026-06-09 | script | `plot_sapphire_scattering.py` |  |
| 2026-06-09 | script | `run_debug_test.sh` |  |
| 2026-06-10 | code | `G4CMPPolaronFormation_2.cc` |  |
