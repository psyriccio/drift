import argparse
import asyncio
import time

import measure_factory_serial as serial_tool


COUNTERS = ("deadline", "underruns", "queue_overflows")


async def run(args):
    serial_tool.soak_ble.VERSION = args.protocol
    client = serial_tool.SerialClient(args.port, args.baud)
    link = serial_tool.SerialLink(client)
    await asyncio.sleep(0.3)
    await link.send(0x10, b"\x01")
    previous = await link.state()
    localized = []
    late = []
    try:
        for cycle in range(args.cycles):
            factory = args.scenes[cycle % len(args.scenes)]
            started = time.monotonic()
            if not args.control:
                ack = await link.command(0x2C, bytes([factory]))
                if ack[1] != 0:
                    raise RuntimeError(f"factory {factory} load failed: {ack.hex()}")
                await link.send(0x10, b"\x01")
            print(f"cycle={cycle} factory={factory} control={args.control}", flush=True)
            while True:
                state = await link.state()
                elapsed = time.monotonic() - started
                changes = {
                    name: (state[name] - previous[name]) & 0xFFFF
                    for name in COUNTERS
                }
                previous = state
                if any(changes.values()):
                    event = (cycle, round(elapsed, 3), changes,
                             state["render_max_us"])
                    print("fault", event, flush=True)
                    if not args.control and elapsed <= args.window:
                        localized.append(event)
                    elif elapsed > args.window:
                        late.append(event)
                if elapsed >= args.seconds:
                    break
                await asyncio.sleep(args.interval)
    finally:
        client.close()
    print(f"localized={localized} late={late}", flush=True)
    assert not localized, "post-switch transient audio faults detected"
    assert not late, "audio faults continued after the one-shot window"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", default="COM7")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--protocol", type=int, default=23)
    parser.add_argument("--cycles", type=int, default=2)
    parser.add_argument("--seconds", type=float, default=5.0)
    parser.add_argument("--window", type=float, default=3.5)
    parser.add_argument("--interval", type=float, default=0.25)
    parser.add_argument("--scenes", type=int, nargs="+", default=[0, 1])
    parser.add_argument("--control", action="store_true")
    asyncio.run(run(parser.parse_args()))


if __name__ == "__main__":
    main()
