"""Shared style and CSV reader for the sapphire example plots.

Same conventions as docs/verification: labels and ticks 16 pt, legend 13 pt,
units on every axis, Okabe-Ito colours.  Plain matplotlib + numpy.
"""
import sys
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

BLACK, ORANGE, SKY, GREEN, YELLOW, BLUE, VERMIL, PURPLE = (
    "#000000", "#E69F00", "#56B4E9", "#009E73", "#F0E442", "#0072B2",
    "#D55E00", "#CC79A7")
# Particle colours and short labels
PCOL = {"G4CMPDriftElectron": BLUE, "G4CMPDriftHole": VERMIL,
        "G4CMPDriftElectronPolaron": SKY, "G4CMPDriftHolePolaron": PURPLE}
PLAB = {"G4CMPDriftElectron": r"e$^-$", "G4CMPDriftHole": r"h$^+$",
        "G4CMPDriftElectronPolaron": r"e$^-$ polaron",
        "G4CMPDriftHolePolaron": r"h$^+$ polaron"}

plt.rcParams.update({
    "font.size": 16, "axes.labelsize": 16, "axes.titlesize": 16,
    "xtick.labelsize": 16, "ytick.labelsize": 16, "legend.fontsize": 13,
    "legend.frameon": False, "axes.spines.top": False,
    "axes.spines.right": False, "xtick.direction": "out",
    "ytick.direction": "out", "lines.linewidth": 2.0,
    "errorbar.capsize": 3, "savefig.dpi": 200, "savefig.bbox": "tight",
    "pdf.fonttype": 42, "ps.fonttype": 42,
})


def read(path):
    """CSV with '#' lines (provenance, config) and one column line.
    Returns (structured array, dict of '#' lines by first word)."""
    meta, nskip = {}, 0
    with open(path) as f:
        for line in f:
            if not line.startswith("#"):
                break
            nskip += 1
            key, _, val = line[2:].strip().partition(" ")
            meta[key] = val
    arr = np.genfromtxt(path, delimiter=",", names=True, skip_header=nskip,
                        dtype=None, encoding="utf-8", deletechars="")
    return np.atleast_1d(arr), meta


def config(meta):
    """'# config k v k v ...' -> dict"""
    t = meta.get("config", "").split()
    return dict(zip(t[0::2], t[1::2]))


def provenance(meta):
    return (f"commit {meta.get('commit', '?')}, Geant4 {meta.get('geant4', '?')},"
            f" seed {meta.get('seed', '?')}")


def save(fig, name, outdir="figures"):
    Path(outdir).mkdir(parents=True, exist_ok=True)
    for ext in ("png", "pdf"):
        fig.savefig(Path(outdir) / f"{name}.{ext}")
    plt.close(fig)
    print(f"wrote {outdir}/{name}.png/.pdf")


def prefix_arg(default):
    return sys.argv[1] if len(sys.argv) > 1 else default
