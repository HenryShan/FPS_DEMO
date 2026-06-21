#!/usr/bin/env python3
"""Toy attendee client for the FPS_DEMO state sync prototype."""

from __future__ import annotations

import asyncio

from toy_client_common import connect_client, parse_client_args, read_loop, send


async def scripted_attendee(writer: asyncio.StreamWriter) -> None:
    yaw = 180.0
    for tick in range(20):
        await send(writer, {
            "type": "input",
            "move_x": -0.20,
            "move_y": 0.0,
            "yaw": yaw,
            "pitch": 0.0,
            "weapon": "pistol",
        })
        if tick in {4, 8, 12, 16}:
            await send(writer, {"type": "fire", "weapon": "pistol"})
        yaw -= 1.5
        await asyncio.sleep(0.35)

    await asyncio.sleep(2.0)


async def main() -> None:
    args = parse_client_args("attendee")
    reader, writer, player_id = await connect_client(args.name, args.host, args.port)
    read_task = asyncio.create_task(read_loop(reader, f"attendee:{player_id}"))
    try:
        await scripted_attendee(writer)
    finally:
        writer.close()
        await writer.wait_closed()
        read_task.cancel()


if __name__ == "__main__":
    asyncio.run(main())

