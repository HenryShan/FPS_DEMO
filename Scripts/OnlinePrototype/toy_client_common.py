#!/usr/bin/env python3
"""Shared toy client helpers for the state sync prototype."""

from __future__ import annotations

import argparse
import asyncio
import json
from typing import Any


def parse_client_args(default_name: str) -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=7777)
    parser.add_argument("--name", default=default_name)
    return parser.parse_args()


async def send(writer: asyncio.StreamWriter, message: dict[str, Any]) -> None:
    writer.write((json.dumps(message, separators=(",", ":")) + "\n").encode("utf-8"))
    await writer.drain()


async def read_loop(reader: asyncio.StreamReader, label: str) -> None:
    while True:
        raw = await reader.readline()
        if not raw:
            print(f"[{label}] disconnected")
            return
        message = json.loads(raw.decode("utf-8"))
        msg_type = message.get("type")
        if msg_type == "snapshot":
            snapshot = message["snapshot"]
            players = snapshot.get("players", {})
            scores = {pid: state.get("score") for pid, state in players.items()}
            hp = {pid: state.get("hp") for pid, state in players.items()}
            print(f"[{label}] tick={snapshot.get('tick')} phase={snapshot.get('phase')} scores={scores} hp={hp}")
        else:
            print(f"[{label}] {message}")


async def connect_client(name: str, host: str, port: int) -> tuple[asyncio.StreamReader, asyncio.StreamWriter, str]:
    reader, writer = await asyncio.open_connection(host, port)
    await send(writer, {"type": "hello", "name": name})
    raw = await reader.readline()
    welcome = json.loads(raw.decode("utf-8"))
    if welcome.get("type") != "welcome":
        raise RuntimeError(f"expected welcome, got {welcome}")
    player_id = str(welcome["player_id"])
    print(f"[{name}] connected as {player_id}")
    return reader, writer, player_id

