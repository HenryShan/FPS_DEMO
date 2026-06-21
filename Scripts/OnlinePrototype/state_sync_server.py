#!/usr/bin/env python3
"""Toy host-authoritative state-sync server for FPS_DEMO.

This is a protocol prototype, not production netcode. It models the same
authority split Unreal should use later: clients send intents, the host server
owns gameplay truth, and clients receive snapshots/events.
"""

from __future__ import annotations

import argparse
import asyncio
import json
import math
import time
from dataclasses import dataclass, field
from typing import Any


TICK_RATE = 20.0
DT = 1.0 / TICK_RATE
MAX_PLAYERS = 2
PLAYER_MAX_HP = 500.0
PLAYER_RESPAWN_SECONDS = 5.0
NPC_RESPAWN_SECONDS = 10.0
NPC_MAX_HP = 100.0
NPC_KILL_SCORE = 10
PLAYER_KILL_SCORE = 25
GRENADE_REWARD_SCORE = 100
PISTOL_DAMAGE = 25.0
GRENADE_DAMAGE = 60.0
PLAYER_SPEED = 450.0
GOAL_LOCATION = {"x": 0.0, "y": 0.0, "z": 1200.0}
GOAL_HALF_EXTENT = {"x": 150.0, "y": 150.0, "z": 25.0}


def now() -> float:
    return time.monotonic()


def clamp(value: float, low: float, high: float) -> float:
    return max(low, min(high, value))


def distance2(a: dict[str, float], b: dict[str, float]) -> float:
    dx = a["x"] - b["x"]
    dy = a["y"] - b["y"]
    dz = a["z"] - b["z"]
    return dx * dx + dy * dy + dz * dz


@dataclass
class PlayerState:
    player_id: str
    name: str
    role: str
    connected: bool = True
    ready: bool = True
    hp: float = PLAYER_MAX_HP
    alive: bool = True
    respawn_at: float | None = None
    score: int = 0
    reward_score: int = 0
    weapons: list[str] = field(default_factory=lambda: ["pistol"])
    current_weapon: str = "pistol"
    pos: dict[str, float] = field(default_factory=lambda: {"x": 0.0, "y": 0.0, "z": 120.0})
    rot: dict[str, float] = field(default_factory=lambda: {"yaw": 0.0, "pitch": 0.0})
    vel: dict[str, float] = field(default_factory=lambda: {"x": 0.0, "y": 0.0, "z": 0.0})
    input: dict[str, Any] = field(default_factory=dict)


@dataclass
class NPCState:
    npc_id: str = "npc_0"
    hp: float = NPC_MAX_HP
    alive: bool = True
    respawn_at: float | None = None
    pos: dict[str, float] = field(default_factory=lambda: {"x": 1000.0, "y": 0.0, "z": 120.0})


@dataclass
class ClientConnection:
    player_id: str
    reader: asyncio.StreamReader
    writer: asyncio.StreamWriter


class StateSyncServer:
    def __init__(self) -> None:
        self.players: dict[str, PlayerState] = {}
        self.clients: dict[str, ClientConnection] = {}
        self.npc = NPCState()
        self.match_phase = "playing"
        self.winner: str | None = None
        self.tick_index = 0
        self._lock = asyncio.Lock()

    async def start(self, host: str, port: int) -> None:
        server = await asyncio.start_server(self.handle_client, host, port)
        sockets = ", ".join(str(sock.getsockname()) for sock in server.sockets or [])
        print(f"state sync server listening on {sockets}")
        async with server:
            await asyncio.gather(server.serve_forever(), self.sim_loop())

    async def sim_loop(self) -> None:
        while True:
            await asyncio.sleep(DT)
            async with self._lock:
                self.tick()
                snapshot = self.snapshot()
            await self.broadcast({"type": "snapshot", "snapshot": snapshot})

    async def handle_client(self, reader: asyncio.StreamReader, writer: asyncio.StreamWriter) -> None:
        player_id: str | None = None
        try:
            hello = await self.read_message(reader)
            if hello.get("type") != "hello":
                await self.send(writer, {"type": "error", "message": "first message must be hello"})
                return

            async with self._lock:
                player_id = self.register_player(str(hello.get("name", "player")))
                self.clients[player_id] = ClientConnection(player_id, reader, writer)
                snapshot = self.snapshot()

            await self.send(writer, {"type": "welcome", "player_id": player_id, "snapshot": snapshot})
            await self.broadcast_event("player_joined", {"player_id": player_id})

            while True:
                message = await self.read_message(reader)
                async with self._lock:
                    await self.handle_message(player_id, message)

        except (asyncio.IncompleteReadError, ConnectionResetError):
            pass
        finally:
            if player_id:
                async with self._lock:
                    if player_id in self.players:
                        self.players[player_id].connected = False
                    self.clients.pop(player_id, None)
                await self.broadcast_event("player_left", {"player_id": player_id})
            writer.close()
            await writer.wait_closed()

    async def read_message(self, reader: asyncio.StreamReader) -> dict[str, Any]:
        raw = await reader.readline()
        if not raw:
            raise asyncio.IncompleteReadError(raw, None)
        return json.loads(raw.decode("utf-8"))

    async def handle_message(self, player_id: str, message: dict[str, Any]) -> None:
        msg_type = message.get("type")
        player = self.players[player_id]

        if msg_type == "input":
            player.input = {
                "move_x": clamp(float(message.get("move_x", 0.0)), -1.0, 1.0),
                "move_y": clamp(float(message.get("move_y", 0.0)), -1.0, 1.0),
                "yaw": float(message.get("yaw", player.rot["yaw"])),
                "pitch": float(message.get("pitch", player.rot["pitch"])),
            }
            player.current_weapon = str(message.get("weapon", player.current_weapon))
            return

        if msg_type == "fire":
            self.handle_fire(player, str(message.get("weapon", player.current_weapon)))
            return

        if msg_type == "reset_match":
            if player.role != "host":
                await self.send(self.clients[player_id].writer, {"type": "error", "message": "reset is host-only"})
                return
            self.reset_match()
            await self.broadcast_event("match_reset", {})
            return

        if msg_type == "ping":
            await self.send(self.clients[player_id].writer, {"type": "pong", "server_time": now()})
            return

        await self.send(self.clients[player_id].writer, {"type": "error", "message": f"unknown message type {msg_type!r}"})

    def register_player(self, name: str) -> str:
        if len(self.players) >= MAX_PLAYERS:
            raise RuntimeError("server full")
        slot = len(self.players)
        player_id = f"p{slot + 1}"
        role = "host" if slot == 0 else "attendee"
        spawn_x = -300.0 if slot == 0 else 300.0
        self.players[player_id] = PlayerState(
            player_id=player_id,
            name=name,
            role=role,
            pos={"x": spawn_x, "y": 0.0, "z": 120.0},
        )
        return player_id

    def tick(self) -> None:
        self.tick_index += 1
        if self.match_phase != "playing":
            return

        current_time = now()
        for player in self.players.values():
            if not player.alive and player.respawn_at is not None and current_time >= player.respawn_at:
                self.respawn_player(player)
            if player.alive:
                self.integrate_player(player)
                self.check_goal(player)

        if not self.npc.alive and self.npc.respawn_at is not None and current_time >= self.npc.respawn_at:
            self.npc.hp = NPC_MAX_HP
            self.npc.alive = True
            self.npc.respawn_at = None

    def integrate_player(self, player: PlayerState) -> None:
        move_x = float(player.input.get("move_x", 0.0))
        move_y = float(player.input.get("move_y", 0.0))
        player.rot["yaw"] = float(player.input.get("yaw", player.rot["yaw"]))
        player.rot["pitch"] = float(player.input.get("pitch", player.rot["pitch"]))

        length = math.sqrt(move_x * move_x + move_y * move_y)
        if length > 1.0:
            move_x /= length
            move_y /= length

        player.vel["x"] = move_x * PLAYER_SPEED
        player.vel["y"] = move_y * PLAYER_SPEED
        player.pos["x"] += player.vel["x"] * DT
        player.pos["y"] += player.vel["y"] * DT

    def handle_fire(self, shooter: PlayerState, weapon: str) -> None:
        if self.match_phase != "playing" or not shooter.alive:
            return

        damage = GRENADE_DAMAGE if weapon == "grenade_launcher" and weapon in shooter.weapons else PISTOL_DAMAGE
        target_player = self.find_player_target(shooter)
        if target_player:
            self.apply_player_damage(shooter, target_player, damage)
            return

        if self.npc.alive and distance2(shooter.pos, self.npc.pos) <= 1400.0 * 1400.0:
            self.apply_npc_damage(shooter, damage)

    def find_player_target(self, shooter: PlayerState) -> PlayerState | None:
        for target in self.players.values():
            if target.player_id == shooter.player_id or not target.alive:
                continue
            if distance2(shooter.pos, target.pos) <= 1400.0 * 1400.0:
                return target
        return None

    def apply_player_damage(self, shooter: PlayerState, target: PlayerState, damage: float) -> None:
        target.hp = max(0.0, target.hp - damage)
        asyncio.create_task(self.broadcast_event("hit", {
            "shooter": shooter.player_id,
            "target": target.player_id,
            "damage": damage,
            "target_hp": target.hp,
        }))
        if target.hp <= 0.0:
            self.kill_player(shooter, target)

    def apply_npc_damage(self, shooter: PlayerState, damage: float) -> None:
        self.npc.hp = max(0.0, self.npc.hp - damage)
        asyncio.create_task(self.broadcast_event("hit", {
            "shooter": shooter.player_id,
            "target": self.npc.npc_id,
            "damage": damage,
            "target_hp": self.npc.hp,
        }))
        if self.npc.hp <= 0.0:
            self.npc.alive = False
            self.npc.respawn_at = now() + NPC_RESPAWN_SECONDS
            self.award_score(shooter, NPC_KILL_SCORE)
            asyncio.create_task(self.broadcast_event("death", {
                "target": self.npc.npc_id,
                "killer": shooter.player_id,
                "respawn_in": NPC_RESPAWN_SECONDS,
            }))

    def kill_player(self, killer: PlayerState, victim: PlayerState) -> None:
        victim.alive = False
        victim.respawn_at = now() + PLAYER_RESPAWN_SECONDS
        self.award_score(killer, PLAYER_KILL_SCORE)
        asyncio.create_task(self.broadcast_event("death", {
            "target": victim.player_id,
            "killer": killer.player_id,
            "respawn_in": PLAYER_RESPAWN_SECONDS,
        }))

    def award_score(self, player: PlayerState, amount: int) -> None:
        player.score += amount
        player.reward_score += amount
        while player.reward_score >= GRENADE_REWARD_SCORE:
            player.reward_score -= GRENADE_REWARD_SCORE
            if "grenade_launcher" not in player.weapons:
                player.weapons.append("grenade_launcher")
            asyncio.create_task(self.broadcast_event("reward", {
                "player_id": player.player_id,
                "weapon": "grenade_launcher",
            }))

    def respawn_player(self, player: PlayerState) -> None:
        player.hp = PLAYER_MAX_HP
        player.alive = True
        player.respawn_at = None
        player.pos = {"x": -300.0 if player.player_id == "p1" else 300.0, "y": 0.0, "z": 120.0}
        player.vel = {"x": 0.0, "y": 0.0, "z": 0.0}
        asyncio.create_task(self.broadcast_event("respawn", {"player_id": player.player_id}))

    def check_goal(self, player: PlayerState) -> None:
        if (
            abs(player.pos["x"] - GOAL_LOCATION["x"]) <= GOAL_HALF_EXTENT["x"]
            and abs(player.pos["y"] - GOAL_LOCATION["y"]) <= GOAL_HALF_EXTENT["y"]
            and abs(player.pos["z"] - GOAL_LOCATION["z"]) <= GOAL_HALF_EXTENT["z"]
        ):
            self.match_phase = "game_over"
            self.winner = player.player_id
            asyncio.create_task(self.broadcast_event("win", {"winner": player.player_id}))

    def reset_match(self) -> None:
        self.match_phase = "playing"
        self.winner = None
        self.npc = NPCState()
        for index, player in enumerate(self.players.values()):
            player.hp = PLAYER_MAX_HP
            player.alive = True
            player.respawn_at = None
            player.score = 0
            player.reward_score = 0
            player.weapons = ["pistol"]
            player.current_weapon = "pistol"
            player.pos = {"x": -300.0 if index == 0 else 300.0, "y": 0.0, "z": 120.0}
            player.vel = {"x": 0.0, "y": 0.0, "z": 0.0}

    def snapshot(self) -> dict[str, Any]:
        return {
            "tick": self.tick_index,
            "phase": self.match_phase,
            "winner": self.winner,
            "goal": {"location": GOAL_LOCATION, "half_extent": GOAL_HALF_EXTENT},
            "players": {pid: self.serialize_player(player) for pid, player in self.players.items()},
            "npcs": {self.npc.npc_id: {
                "hp": self.npc.hp,
                "alive": self.npc.alive,
                "respawn_at": self.npc.respawn_at,
                "pos": self.npc.pos,
            }},
        }

    def serialize_player(self, player: PlayerState) -> dict[str, Any]:
        return {
            "name": player.name,
            "role": player.role,
            "connected": player.connected,
            "ready": player.ready,
            "hp": player.hp,
            "alive": player.alive,
            "respawn_at": player.respawn_at,
            "score": player.score,
            "reward_score": player.reward_score,
            "weapons": player.weapons,
            "current_weapon": player.current_weapon,
            "pos": player.pos,
            "rot": player.rot,
            "vel": player.vel,
        }

    async def broadcast_event(self, event_name: str, payload: dict[str, Any]) -> None:
        await self.broadcast({"type": "event", "event": event_name, "payload": payload})

    async def broadcast(self, message: dict[str, Any]) -> None:
        dead: list[str] = []
        for player_id, client in self.clients.items():
            try:
                await self.send(client.writer, message)
            except ConnectionError:
                dead.append(player_id)
        for player_id in dead:
            self.clients.pop(player_id, None)

    async def send(self, writer: asyncio.StreamWriter, message: dict[str, Any]) -> None:
        writer.write((json.dumps(message, separators=(",", ":")) + "\n").encode("utf-8"))
        await writer.drain()


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=7777)
    return parser.parse_args()


def main() -> None:
    args = parse_args()
    asyncio.run(StateSyncServer().start(args.host, args.port))


if __name__ == "__main__":
    main()

