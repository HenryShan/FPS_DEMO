# FPS_DEMO Online Prototype

This folder contains a small host-authoritative state-sync prototype for the
two-player shooter mode. It is not wired into Unreal yet. It is a protocol and
server behavior test bed for the later C++/UE integration.

## Official UE Networking Reference

Epic's official multiplayer model is server authoritative state replication:
clients send requests/RPCs, the server owns gameplay truth, and replicated actor
properties / RPC events update clients. This is state sync, not frame sync.

Relevant official examples/docs:

- Lyra Starter Game: Epic's current official multiplayer sample project. It
  demonstrates replicated gameplay actors, player state, game state, equipment,
  abilities, and server-authoritative gameplay flow.
- Unreal networking docs: actor replication, replicated properties, relevancy,
  server/client/multicast RPCs, and dedicated/listen server setup.
- Network Features / Content Examples style samples: small focused examples for
  replicated movement, replicated variables, and RPC behavior.

For this project, the direct UE implementation should eventually use Unreal's
built-in listen server rather than a custom socket server. This prototype exists
to settle the state model and request/event vocabulary.

## State To Sync

### Priority 0: Match-Critical

- Match phase: lobby/menu, playing, game_over.
- Player slots: connected players, host/attendee assignment, ready state.
- Player transform: location, rotation/yaw, velocity, movement mode.
- Player combat state: HP, dead/alive, respawn deadline, team/player index.
- Shots/projectiles: fire requests, spawned projectile ids, transforms,
  velocities, explosion events, hit confirmations.
- Damage results: target id, new HP, death events, killer id.
- Win condition: goal reached, winner id, reset/return-to-menu.
- Scores and reward score: visible score, reward score toward grenade launcher.
- Inventory/current weapon: pistol/rifle/grenade launcher ownership, selected
  weapon, ammo/magazine values if ammo becomes finite.

### Priority 1: Gameplay-Visible World State

- NPCs: spawn/despawn, transform, HP, target, death, respawn timer.
- Damageable static meshes: HP, can receive damage, destruction animation/state.
- Physics impulses that affect characters or relevant objects.
- Goal plate state and trigger enabled/disabled.
- Door/openable state: open/closed/moving, current alpha, timers.

### Priority 2: Client Presentation

- Hit markers and damage indicators.
- HP text above heads.
- Local weapon recoil/camera shake.
- Muzzle flashes, projectile trails, explosion VFX, sounds.
- UI menu/game-over overlays.
- Non-authoritative animation pose details.

## Prototype Protocol

Transport: TCP, newline-delimited JSON.

Client to server:

- `hello`: `{ "type": "hello", "name": "host" }`
- `input`: movement/look/fire intent for this tick.
- `fire`: explicit weapon fire request.
- `reset_match`: host-only reset.
- `ping`: diagnostic.

Server to client:

- `welcome`: assigned player id and current snapshot.
- `snapshot`: authoritative world state.
- `event`: discrete gameplay event such as hit, death, respawn, reward, win.
- `error`: rejected request.
- `pong`: diagnostic response.

Run:

```powershell
python Scripts\OnlinePrototype\state_sync_server.py
python Scripts\OnlinePrototype\toy_host_client.py
python Scripts\OnlinePrototype\toy_attendee_client.py
```

