"""Frequency response of the XylemPop anti-alias filter from its component values."""
import math

R = 2000.0
SECTIONS = [(549e-12, 511e-12), (750e-12, 375e-12), (2.05e-9, 137e-12)]
FIRST_DRAFT = [(1.08e-9, 920e-12), (2.61e-9, 383e-12)]


def gain(f, sections=SECTIONS):
    """Magnitude of the cascaded unity-gain Sallen-Key low-pass sections (equal resistors)."""
    w = 2 * math.pi * f
    total = 1.0
    for c1, c2 in sections:
        total *= 1 / abs(complex(1 - w * w * R * R * c1 * c2, w * 2 * R * c2))
    return total
