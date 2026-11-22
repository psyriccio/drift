import argparse
import asyncio
import struct
import time

from bleak import BleakClient, BleakScanner

MAGIC0 = 0xA5
MAGIC1 = 0x5A
VERSION = 0x17
SERVICE = "44524946-5403-4a11-8a2b-445249465403"
COMMAND = "44524946-5404-4a11-8a2b-445249465403"
STATE = "44524946-5405-4a11-8a2b-445249465403"
MIDI = "7772e5db-3868-4112-a1a9-f2669d106bf3"
PARAM_MASTER_VOLUME = 0x0900
PARAM_MACRO_BASE = 0x0C00
PARAM_MACRO_STRIDE = 0x10


def crc8(data):
    crc = 0
    for value in data:
        crc ^= value
        for _ in range(8):
            crc = ((crc << 1) ^ 0x07) & 0xFF if crc & 0x80 else (crc << 1) & 0xFF
    return crc


def frame(opcode, seq, payload=b""):
    out = bytearray([MAGIC0, MAGIC1, VERSION, opcode, seq,
                     len(payload) & 0xFF, (len(payload) >> 8) & 0xFF])
    out.extend(payload)
    out.append(crc8(out[2:]))
    return bytes(out)


def parse_frames(buffer):
    frames = []
    while len(buffer) >= 8:
        if buffer[0] != MAGIC0:
            buffer.pop(0)
            continue
        length = buffer[5] | (buffer[6] << 8)
        total = length + 8
        if len(buffer) < total:
            break
        data = bytes(buffer[:total])
        if data[1] == MAGIC1 and data[2] == VERSION:
            frames.append(data)
            del buffer[:total]
        else:
            buffer.pop(0)
    return frames


def u16(data, offset):
    return int.from_bytes(data[offset:offset + 2], "little")


def u32(data, offset):
    return int.from_bytes(data[offset:offset + 4], "little")


def u64(data, offset):
    return int.from_bytes(data[offset:offset + 8], "little")


class Link:
    def __init__(self, client):
        self.client = client
        self.buffer = bytearray()
        self.frames = []
        self.seq = 40
        self.snapshots = {}
        self.snapshot_counts = {}

    def on_notify(self, _char, data):
        self.buffer.extend(data)
        for item in parse_frames(self.buffer):
            self.frames.append(item)
            if item[3] == 0x83:
                payload = item[7:-1]
                snapshot = payload[0]
                index = payload[1]
                count = payload[2]
                self.snapshots.setdefault(snapshot, {})[index] = payload[4:]
                self.snapshot_counts[snapshot] = count

    async def send(self, opcode, payload=b""):
        self.seq = (self.seq + 1) & 0xFF
        await self.client.write_gatt_char(
            COMMAND, frame(opcode, self.seq, payload), response=False)

    async def command(self, opcode, payload=b"", timeout=2.0):
        self.seq = (self.seq + 1) & 0xFF
        seq = self.seq
        await self.client.write_gatt_char(
            COMMAND, frame(opcode, seq, payload), response=False)
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            for item in list(self.frames):
                if item[3] == 0x81 and item[4] == seq:
                    self.frames.remove(item)
                    return item[7:-1]
            await asyncio.sleep(0.02)
        raise TimeoutError(f"no ack for op {opcode:#x} seq {seq}")

    async def set_param(self, param, value):
        await self.send(0x11, struct.pack("<hi", param, value))

    async def state(self, timeout=3.0):
        self.frames.clear()
        self.snapshots.clear()
        self.snapshot_counts.clear()
        self.seq = (self.seq + 1) & 0xFF
        seq = self.seq
        await self.client.write_gatt_char(COMMAND, frame(0x02, seq),
                                          response=False)
        deadline = time.monotonic() + timeout
        complete = []
        while time.monotonic() < deadline:
            complete = [
                snapshot for snapshot, chunks in self.snapshots.items()
                if self.snapshot_counts.get(snapshot, 0) > 0 and
                all(index in chunks
                    for index in range(self.snapshot_counts[snapshot]))
            ]
            if complete:
                break
            await asyncio.sleep(0.02)
        if not complete:
            raise TimeoutError("no complete state snapshot")
        snapshot = max(complete)
        chunks = self.snapshots[snapshot]
        assembled = b"".join(chunks[index] for index in sorted(chunks))
        if assembled[3] != 0x82:
            raise ValueError(f"bad state frame opcode {assembled[3]:#x}")
        payload = assembled[7:-1]
        if len(payload) != 1024:
            raise ValueError(f"bad state length {len(payload)}")
        return {
            "schema": u16(payload, 0),
            "bpm": u16(payload, 2),
            "flags": payload[6],
            "clock": u64(payload, 8),
            "beat": u64(payload, 16),
            "blocks": u32(payload, 28),
            "render_avg_us": u16(payload, 32),
            "render_max_us": u16(payload, 34),
            "cpu_permille": u16(payload, 36),
            "deadline": u16(payload, 38),
            "underruns": u16(payload, 40),
            "queue_overflows": u16(payload, 42),
            "heap_free": u32(payload, 58),
            "heap_min": u32(payload, 62),
            "heap_largest": u32(payload, 66),
            "control": [u16(payload, 868), u16(payload, 870),
                        u16(payload, 872)],
        }


async def connect():
    scanner = BleakScanner()
    found = await scanner.find_device_by_filter(
        lambda device, advertisement:
            device.name is not None and "DRIFT" in device.name,
        timeout=12.0)
    if found is None:
        raise RuntimeError("DRIFT not found")
    client = BleakClient(found, winrt={"use_cached_services": False})
    await client.connect()
    link = Link(client)
    await client.start_notify(STATE, link.on_notify)
    return link


async def reconnect(link):
    try:
        await link.client.disconnect()
    except Exception:
        pass
    await asyncio.sleep(0.5)
    return await connect()


async def run(args):
    link = await connect()
    print("CONNECTED", link.client.address, flush=True)
    ack = await link.command(0x2C, bytes([args.factory]))
    if ack[1] != 0:
        raise RuntimeError(f"factory load failed: {ack.hex()}")
    await link.send(0x10, bytes([1]))
    await asyncio.sleep(1.0)
    await asyncio.sleep(args.settle)
    state = await link.state()
    if not (state["flags"] & 0x01):
        raise RuntimeError("transport did not start")
    baseline_underruns = state["underruns"]
    baseline_overflows = state["queue_overflows"]
    baseline_deadline = state["deadline"]
    start = time.monotonic()
    deadline = start + args.minutes * 60.0
    last_status = start
    last_midi = start
    last_reconnect = start
    previous_clock = state["clock"]
    previous_free = None
    baseline_free = None
    minimum_free = 10 ** 9
    reconnects = 0
    state_reads = 0
    note_cycles = 0
    print("SOAK_START", {
        "minutes": args.minutes,
        "factory": args.factory,
        "clock": state["clock"],
        "beat": state["beat"],
    }, flush=True)

    while time.monotonic() < deadline:
        now = time.monotonic()
        if now - last_reconnect >= args.reconnect_minutes * 60.0:
            link = await reconnect(link)
            reconnects += 1
            last_reconnect = time.monotonic()
            print("RECONNECT", reconnects, flush=True)
        state = await link.state()
        state_reads += 1
        if state["clock"] < previous_clock:
            raise RuntimeError(
                f"audio clock regressed {previous_clock} -> {state['clock']}")
        if not (state["flags"] & 0x01):
            raise RuntimeError("transport stopped during soak")
        previous_clock = state["clock"]

        if now - last_midi >= 5.0:
            note = 48 + (note_cycles % 12)
            await link.send(0x12, bytes([note, 96]))
            await asyncio.sleep(0.08)
            await link.send(0x13, bytes([note, 0]))
            note_cycles += 1
            last_midi = now

        if now - last_status >= 60.0:
            if baseline_free is None:
                baseline_free = state["heap_free"]
            minimum_free = min(minimum_free, state["heap_free"])
            if previous_free is not None and state["heap_free"] < previous_free - 2048:
                print("HEAP_DROP", previous_free, state["heap_free"],
                      flush=True)
            previous_free = state["heap_free"]
            print("STATUS", {
                "elapsed_s": round(now - start),
                "clock": state["clock"],
                "beat": state["beat"],
                "heap_free": state["heap_free"],
                "heap_min": state["heap_min"],
                "cpu_permille": state["cpu_permille"],
                "underruns": state["underruns"] - baseline_underruns,
                "deadline": state["deadline"] - baseline_deadline,
                "i2s_overflows":
                    state["queue_overflows"] - baseline_overflows,
                "control": state["control"],
            }, flush=True)
            last_status = now

        await asyncio.sleep(args.interval)

    final_state = await link.state()
    await link.client.disconnect()
    if final_state["clock"] <= state["clock"]:
        raise RuntimeError("audio clock did not advance at soak end")
    if final_state["underruns"] != baseline_underruns:
        raise RuntimeError(
            f"underruns rose {baseline_underruns} -> "
            f"{final_state['underruns']}")
    if final_state["queue_overflows"] != baseline_overflows:
        raise RuntimeError(
            f"i2s overflows rose {baseline_overflows} -> "
            f"{final_state['queue_overflows']}")
    if baseline_free is not None and final_state["heap_free"] < baseline_free - 4096:
        raise RuntimeError(
            f"heap fell from {baseline_free} to {final_state['heap_free']}")
    print("SOAK_OK", {
        "minutes": args.minutes,
        "state_reads": state_reads,
        "note_cycles": note_cycles,
        "reconnects": reconnects,
        "heap_free": final_state["heap_free"],
        "heap_min": final_state["heap_min"],
        "heap_largest": final_state["heap_largest"],
        "cpu_permille": final_state["cpu_permille"],
        "underruns": final_state["underruns"] - baseline_underruns,
        "i2s_overflows":
            final_state["queue_overflows"] - baseline_overflows,
        "deadline_misses": final_state["deadline"] - baseline_deadline,
        "control": final_state["control"],
        "final_clock": final_state["clock"],
    }, flush=True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--minutes", type=float, default=30.0)
    parser.add_argument("--factory", type=int, default=3, choices=range(114))
    parser.add_argument("--interval", type=float, default=1.0)
    parser.add_argument("--settle", type=float, default=8.0)
    parser.add_argument("--reconnect-minutes", type=float, default=10.0)
    asyncio.run(run(parser.parse_args()))


if __name__ == "__main__":
    main()
