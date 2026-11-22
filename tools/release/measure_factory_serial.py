import argparse
import asyncio
import sys
import threading
import time

import serial

sys.path.insert(0, "tools/release")
import soak_ble  # noqa: E402

BLOCK_PERIOD_US = 384.0 * 1000000.0 / 44100.0
FACTORY_NAMES = [
    "Slow Field",
    "Shortwave Garden",
    "Rust Mechanics",
    "Falling Orbits",
    "Glass Estuary",
    "Low Tide Relay",
    "Aerial Ferrofluid",
    "Distant Chapel",
    "Solar Dust",
    "Rain on Glass",
    "Suspended Signal",
    "Granite Harmonics",
    "Polar Loom",
    "Night Reservoir",
    "Velvet Meridian",
    "Glassine Canopy",
    "Subterranean Bloom",
    "Cinder Horizon",
    "Silent Relay",
    "Opaline Drift",
    "Winter Sirens",
    "Hollow Aurora",
    "Memory Bracken",
    "Eventide Static",
    "Fracture Nursery",
    "Copper Polynomial",
    "Broken Tessellations",
    "Latency Cathedral",
    "Glass Cipher",
    "Servo Lament",
    "Violet Interrupt",
    "Asymmetric Bloom",
    "Null Pointer Dub",
    "Terminal Frost",
    "Parallax Servo",
    "Iridescent Glitch",
    "Fractal Knife",
    "Modular Torrent",
    "Cobalt Syntax",
    "Broken Vector",
    "Chrome Labyrinth",
    "Phantom Register",
    "Pixel Requiem",
    "Machine Reverie",
    "Blackboard Echo",
    "Copper Spring Dub",
    "Midnight Version",
    "Red Clay Echoes",
    "Submarine Skank",
    "Velvet One Drop",
    "Static Horizon Dub",
    "Thunderclap Tape",
    "Ghost Channel",
    "Kingston Orbital",
    "Concrete Pulse",
    "Berlin Shadows",
    "Acid Meridian",
    "Warehouse Signal",
    "Hypnotic Circuit",
    "Detroit Dawn",
    "Sub Bass Ritual",
    "Modular Pressure",
    "Iron Cathedral",
    "Rave Ghost",
    "Kinetic Bloom",
    "Midnight Motor",
    "Tunnel Vision",
    "Analog Surge",
    "Industrial Rite",
    "Strobe Memory",
    "Machine Funk",
    "Acid Rain",
    "Afterhours Relay",
    "Final Sequence",
    "Breakwater",
    "Jungle Circuit",
    "Sub Pressure",
    "Amen Signal",
    "Liquid Meridian",
    "Roller State",
    "Neuro Current",
    "Night Transit",
    "Bassline Oracle",
    "Chrome Breaks",
    "Deep Step",
    "Razor Rhythm",
    "Velvet Jungle",
    "Darkside Relay",
    "Solar Roller",
    "Ghost Amen",
    "Urban Frequency",
    "Fractal Break",
    "Low End Theory",
    "Final Drop",
    "Goa Horizon",
    "Fractal Forest",
    "Psychedelic Pulse",
    "Alien Ritual",
    "Full On Sunrise",
    "Twilight Circuit",
    "Mushroom Signal",
    "Astral Bass",
    "Sonic Mandala",
    "Lunar Trip",
    "Electric Shaman",
    "Hyperspace Relay",
    "Crystal Trance",
    "Quantum Kriya",
    "Neon Serpent",
    "Cosmic Offbeat",
    "Digital Soma",
    "Infinite Loop",
    "Desert Yantra",
    "Final Ascension",
]


class SerialClient:
    def __init__(self, port, baud=115200):
        self.serial = serial.Serial(port, baud, timeout=0.05)
        self.lock = threading.Lock()
        self.link = None
        self.running = True
        self.reader = threading.Thread(target=self._read, daemon=True)
        self.reader.start()

    def _read(self):
        while self.running:
            try:
                data = self.serial.read(4096)
            except serial.SerialException:
                break
            if data and self.link is not None:
                self.link.on_notify(None, data)

    def close(self):
        self.running = False
        self.serial.close()

    async def write_gatt_char(self, _characteristic, data, response=False):
        del response
        with self.lock:
            self.serial.write(data)
            self.serial.flush()


class SerialLink(soak_ble.Link):
    def __init__(self, client):
        super().__init__(client)
        client.link = self

    async def state(self, timeout=3.0):
        self.frames.clear()
        self.seq = (self.seq + 1) & 0xFF
        seq = self.seq
        await self.client.write_gatt_char(
            soak_ble.COMMAND, soak_ble.frame(0x02, seq), response=False)
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            for item in list(self.frames):
                if item[3] == 0x82 and item[4] == seq:
                    self.frames.remove(item)
                    payload = item[7:-1]
                    if len(payload) != 1024:
                        raise ValueError(f"bad state length {len(payload)}")
                    return {
                        "schema": soak_ble.u16(payload, 0),
                        "bpm": soak_ble.u16(payload, 2),
                        "flags": payload[6],
                        "clock": soak_ble.u64(payload, 8),
                        "beat": soak_ble.u64(payload, 16),
                        "blocks": soak_ble.u32(payload, 28),
                        "render_avg_us": soak_ble.u16(payload, 32),
                        "render_max_us": soak_ble.u16(payload, 34),
                        "cpu_permille": soak_ble.u16(payload, 36),
                        "deadline": soak_ble.u16(payload, 38),
                        "underruns": soak_ble.u16(payload, 40),
                        "queue_overflows": soak_ble.u16(payload, 42),
                        "heap_free": soak_ble.u32(payload, 58),
                        "heap_min": soak_ble.u32(payload, 62),
                        "heap_largest": soak_ble.u32(payload, 66),
                    }
            await asyncio.sleep(0.01)
        raise TimeoutError("no complete serial state")


async def run(args):
    client = SerialClient(args.port, args.baud)
    link = SerialLink(client)
    await asyncio.sleep(0.5)
    print("serial factory measurement", args.port, flush=True)
    print("| ID | Scene | CPU estimate | Deadline delta | Underruns | "
          "I2S overflows |", flush=True)
    print("|---:|---|---:|---:|---:|---:|", flush=True)
    for factory in range(args.first, args.last + 1):
        ack = await link.command(0x2C, bytes([factory]))
        if ack[1] != 0:
            raise RuntimeError(f"factory {factory} load failed: {ack.hex()}")
        await link.send(0x10, bytes([1]))
        await asyncio.sleep(args.settle)
        start = await link.state()
        await asyncio.sleep(args.seconds)
        end = await link.state()
        blocks = end["blocks"] - start["blocks"]
        if blocks <= 0:
            raise RuntimeError(f"factory {factory}: no audio blocks advanced")
        start_total = start["render_avg_us"] * start["blocks"]
        end_total = end["render_avg_us"] * end["blocks"]
        cpu = (end_total - start_total) / (blocks * BLOCK_PERIOD_US)
        print(
            f"| {factory} | {FACTORY_NAMES[factory]} | {cpu * 100.0:.1f}% | "
            f"{end['deadline'] - start['deadline']} | "
            f"{end['underruns'] - start['underruns']} | "
            f"{end['queue_overflows'] - start['queue_overflows']} |",
            flush=True,
        )
    client.close()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", default="COM7")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--first", type=int, default=0)
    parser.add_argument("--last", type=int, default=73)
    parser.add_argument("--settle", type=float, default=1.0)
    parser.add_argument("--seconds", type=float, default=10.0)
    asyncio.run(run(parser.parse_args()))


if __name__ == "__main__":
    main()
