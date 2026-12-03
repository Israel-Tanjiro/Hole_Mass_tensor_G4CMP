"""Shared style and helpers for the verification figures (docs/NEXT.md).

Axis labels and ticks 16 pt, legend 13 pt; simulation as points with error
bars, reference as a line; a residual/ratio panel under each comparison.
Colours: Okabe-Ito (colour-blind safe).  Plain matplotlib, no other
dependencies; run with python3 from anywhere.
"""
import os
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

HERE = Path(__file__).resolve().parent
DATA = HERE / "data"
FIGS = HERE / "figures"
# Second Geant4 version: VERIFY_SUFFIX=_g4-10.7.4 reads <ID>_g4-10.7.4.csv
# (the Python reference is shared) and writes figures/g4-10.7.4/
SUFFIX = os.environ.get("VERIFY_SUFFIX", "")
if SUFFIX:
    FIGS = FIGS / SUFFIX.lstrip("_")

# Okabe-Ito
BLACK, ORANGE, SKY, GREEN, YELLOW, BLUE, VERMIL, PURPLE = (
    "#000000", "#E69F00", "#56B4E9", "#009E73", "#F0E442", "#0072B2",
    "#D55E00", "#CC79A7")
SIM = BLACK          # Geant4 points
PYMC = BLUE          # independent Python MC points
REF = VERMIL         # reference lines

plt.rcParams.update({
    "font.size": 16, "axes.labelsize": 16, "axes.titlesize": 16,
    "xtick.labelsize": 16, "ytick.labelsize": 16, "legend.fontsize": 13,
    "legend.frameon": False, "axes.spines.top": False,
    "axes.spines.right": False, "xtick.direction": "out",
    "ytick.direction": "out", "lines.linewidth": 2.0,
    "errorbar.capsize": 3, "savefig.dpi": 200, "savefig.bbox": "tight",
    "pdf.fonttype": 42, "ps.fonttype": 42,
})


def read(name):
    """CSV with '#' provenance lines and one column-header line.
    Returns (structured array, dict of header lines)."""
    if SUFFIX and not name.startswith("P_python"):
        name = name.replace(".csv", SUFFIX + ".csv")
    path = DATA / name
    meta, nskip = {}, 0
    with open(path) as f:
        for line in f:
            if not line.startswith("#"):
                break
            nskip += 1
            key, _, val = line[2:].strip().partition(" ")
            meta[key.rstrip(":")] = val
    arr = np.genfromtxt(path, delimiter=",", names=True, skip_header=nskip,
                        dtype=None, encoding="utf-8", deletechars="")
    return arr, meta


def constants(meta_text):
    """Parse 'name value' pairs following 'constants:' in a description."""
    out = {}
    if "constants:" not in meta_text:
        return out
    toks = meta_text.split("constants:")[1].replace(";", " ").split()
    for k, v in zip(toks[0::2], toks[1::2]):
        try:
            out[k] = float(v)
        except ValueError:
            pass
    return out


def provenance(meta):
    return (f"commit {meta.get('commit', '?')}, Geant4 {meta.get('geant4', '?')},"
            f" seed {meta.get('seed', '?')}")


def comparison(figsize=(8, 7), ratio=(3, 1)):
    """Main axes above a residual/ratio axes sharing x."""
    fig, (ax, rx) = plt.subplots(2, 1, figsize=figsize, sharex=True,
                                 gridspec_kw={"height_ratios": ratio,
                                              "hspace": 0.06})
    return fig, ax, rx


def save(fig, name):
    FIGS.mkdir(parents=True, exist_ok=True)
    for ext in ("png", "pdf"):
        fig.savefig(FIGS / f"{name}.{ext}")
    plt.close(fig)
    print(f"wrote {FIGS / name}.png/.pdf")


def zscore(a, sa, b, sb):
    return (a - b) / np.sqrt(sa**2 + sb**2)
