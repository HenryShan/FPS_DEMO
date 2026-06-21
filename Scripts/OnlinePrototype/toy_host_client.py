#!/usr/bin/env python3
"""Toy host client for the FPS_DEMO state sync prototype."""

from __future__ import annotations

import asyncio

from toy_client_common import connect_client, parse_client_args, read_loop, send


async def scripted_host(writer: asyncio.StreamWriter) -> None:
    yaw = 0.0
    for tick in range(18):
        await send(writer, {
            "type": "input",
            "move_x": 0.25,
            "move_y": 0.0,
            "yaw": yaw,
            "pitch": 0.0,
            "weapon": "pistol",
        })
        if tick in {3, 5, 7, 9, 11, 13}:
            await send(writer, {"type": "fire", "weapon": "pistol"})
        yaw += 2.0
        await asyncio.sleep(0.35)

    await asyncio.sleep(2.0)
    await send(writer, {"type": "reset_match"})
    await asyncio.sleep(1.0)


async def main() -> None:
    args = parse_client_args("host")
    reader, writer, player_id = await connect_client(args.name, args.host, args.port)
    read_task = asyncio.create_task(read_loop(reader, f"host:{player_id}"))
    try:
        await scripted_host(writer)
    finally:
        writer.close()
        await writer.wait_closed()
        read_task.cancel()


if __name__ == "__main__":
    asyncio.run(main())

