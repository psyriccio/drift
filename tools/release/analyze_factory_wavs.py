from array import array
from pathlib import Path
import math
import sys
import wave

root = Path(sys.argv[1])
order = [
    "slow-field", "shortwave-garden", "rust-mechanics", "falling-orbits",
    "glass-estuary", "low-tide-relay", "aerial-ferrofluid", "distant-chapel",
    "solar-dust", "rain-on-glass", "suspended-signal", "granite-harmonics",
    "polar-loom", "night-reservoir", "velvet-meridian", "glassine-canopy",
    "subterranean-bloom", "cinder-horizon", "silent-relay", "opaline-drift",
    "winter-sirens", "hollow-aurora", "memory-bracken", "eventide-static",
    "fracture-nursery", "copper-polynomial", "broken-tessellations",
    "latency-cathedral", "glass-cipher", "servo-lament", "violet-interrupt",
    "asymmetric-bloom", "null-pointer-dub", "terminal-frost", "parallax-servo",
    "iridescent-glitch", "fractal-knife", "modular-torrent", "cobalt-syntax",
    "broken-vector", "chrome-labyrinth", "phantom-register", "pixel-requiem",
    "machine-reverie", "blackboard-echo", "copper-spring-dub",
    "midnight-version", "red-clay-echoes", "submarine-skank",
    "velvet-one-drop", "static-horizon-dub", "thunderclap-tape",
    "ghost-channel", "kingston-orbital", "concrete-pulse", "berlin-shadows",
    "acid-meridian", "warehouse-signal", "hypnotic-circuit", "detroit-dawn",
    "sub-bass-ritual", "modular-pressure", "iron-cathedral", "rave-ghost",
    "kinetic-bloom", "midnight-motor", "tunnel-vision", "analog-surge",
    "industrial-rite", "strobe-memory", "machine-funk", "acid-rain",
    "afterhours-relay", "final-sequence", "breakwater", "jungle-circuit",
    "sub-pressure", "amen-signal", "liquid-meridian", "roller-state",
    "neuro-current", "night-transit", "bassline-oracle", "chrome-breaks",
    "deep-step", "razor-rhythm", "velvet-jungle", "darkside-relay",
    "solar-roller", "ghost-amen", "urban-frequency", "fractal-break",
    "low-end-theory", "final-drop", "goa-horizon", "fractal-forest",
    "psychedelic-pulse", "alien-ritual", "full-on-sunrise", "twilight-circuit",
    "mushroom-signal", "astral-bass", "sonic-mandala", "lunar-trip",
    "electric-shaman", "hyperspace-relay", "crystal-trance", "quantum-kriya",
    "neon-serpent", "cosmic-offbeat", "digital-soma", "infinite-loop",
    "desert-yantra", "final-ascension",
]
print("| ID | Scene | Peak | RMS | DC L/R | Correlation | Clipped |")
print("|---:|---|---:|---:|---:|---:|---:|")
failures = []
for index, slug in enumerate(order):
    path = root / f"factory-{slug}.wav"
    with wave.open(str(path), "rb") as source:
        assert source.getnchannels() == 2, path
        assert source.getsampwidth() == 2, path
        assert source.getframerate() == 44100, path
        frames = source.getnframes()
        data = array("h", source.readframes(frames))
    if sys.byteorder != "little":
        data.byteswap()
    left = data[0::2]
    right = data[1::2]
    peak = max(max(map(abs, left)), max(map(abs, right)))
    square_sum = sum(value * value for value in data)
    rms = math.sqrt(square_sum / len(data))
    dc_l = sum(left) / frames
    dc_r = sum(right) / frames
    covariance = sum((l - dc_l) * (r - dc_r) for l, r in zip(left, right))
    energy_l = sum((value - dc_l) ** 2 for value in left)
    energy_r = sum((value - dc_r) ** 2 for value in right)
    correlation = (covariance / math.sqrt(energy_l * energy_r)
                   if energy_l > 0 and energy_r > 0 else 0.0)
    clipped = sum(abs(value) >= 32767 for value in data)
    print(f"| {index} | {slug} | {peak} | {rms:.1f} | {dc_l:.1f} / "
          f"{dc_r:.1f} | {correlation:.3f} | {clipped} |")
    if peak >= 32767 or clipped != 0 or rms <= 1.0:
        failures.append((index, slug))
print(f"count={len(order)} failures={failures}")
assert not failures
