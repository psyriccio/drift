import argparse
import asyncio
import subprocess
import time

import measure_factory_serial as serial_tool


async def run(args):
    client = serial_tool.SerialClient(args.port, args.baud)
    link = serial_tool.SerialLink(client)
    await asyncio.sleep(0.3)
    ack = await link.command(0x2C, bytes([args.factory]))
    assert ack[1] == 0, ack.hex()
    await link.send(0x10, b"\x01")
    await asyncio.sleep(args.play_seconds)
    await link.send(0x10, b"\x00")
    await asyncio.sleep(args.save_seconds)
    client.close()
    subprocess.run(
        ["python", "-m", "esptool", "--port", args.port, "--after",
         "hard-reset", "flash-id"], check=True, timeout=30)
    time.sleep(1.0)
    client = serial_tool.SerialClient(args.port, args.baud)
    link = serial_tool.SerialLink(client)
    await asyncio.sleep(0.5)
    state = await link.state(timeout=5.0)
    client.close()
    print(f"restored bpm={state['bpm']} flags={state['flags']:#x}", flush=True)
    assert state["bpm"] == args.bpm, state
    assert state["flags"] & 0x01 == 0, state


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", default="COM7")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--factory", type=int, default=44)
    parser.add_argument("--bpm", type=int, default=72)
    parser.add_argument("--play-seconds", type=float, default=2.0)
    parser.add_argument("--save-seconds", type=float, default=3.0)
    asyncio.run(run(parser.parse_args()))


if __name__ == "__main__":
    main()
