# AI Console (`AIConsole`)

Companion SML C++ mod for Satisfactory 1.0/1.1 exposing **69 local HTTP/JSON routes** on `http://127.0.0.1:8897` plus a zero-dependency Python 3 MCP stdio server (`mcp_server.py`) so any LLM client can discover and control every system in the game.

## Features (69 Routes)

Query `GET http://127.0.0.1:8897/help` while Satisfactory is running for the live self-documenting endpoint catalog and parameter schemas.

- **Rail & Trains:** stations, freight platforms (load/unload/flip), straight & curved tracks, turnarounds, block & path signals, timetables, per-stop docking rules (`FTrainDockingRuleSet`), train spawning, autopilot/docking/rerail, orphaned train cleanup, global rail graph rebuild, and full network health diagnostics (`/rail_status`).
- **Logistics & Fluids:** Mk.1–2 pipes, hypertubes, Mk.1–6 conveyor lifts, Smart/Programmable Splitter rules, belt item & mixed-belt jam inspection, pipe network flow/headlift inspection, valve flow limits, fluid buffer inspection & network flushing.
- **Factory & Power:** exact/alternate recipe assignment, overclocking/shards, Somersloop production boost, standby/pause toggle, productivity audits, power grid & priority power switch control, generator diagnostics (coal/fuel/nuclear waste), unpowered machine scan, and wire inspection/disconnection.
- **Extractors, Blueprints & Customizer:** hologram-snapped miners (Mk.1–3), oil/water extractors & pressurizers, native `.sbp` blueprint list/create/place, signs, custom colors, 16 global Color Swatches, and foundation/wall Material swaps.
- **Drones, Trucks & Portals:** Drone Port list/rename/pair, Truck Station load/unload mode, wheeled vehicle unstuck/autopilot toggle/path nodes, and 1.0 Main/Satellite Portal linking.
- **Progression, World & Companion:** HUB/Space Elevator/MAM/Hard Drive/AWESOME Sink control, Dimensional Depot read/withdraw/upload, crash-safe inventory transfer, player inventory & equipment, world collectibles (slugs, spheres, somersloops, drop pods), foliage clearing, lights, map markers, radar towers, time-of-day, creature management, multiplayer admin, console command execution, in-game screenshots (`/capture_view`), smooth player movement (`/move_player`), and a transient **AI Pioneer** companion avatar (`/ai_pioneer`).

## MCP Client Configuration

`mcp_server.py` uses only the Python 3 standard library (no `pip` packages needed):

```json
{
  "mcpServers": {
    "satisfactory-ai-console": {
      "command": "python3",
      "args": [
        "/path/to/AIConsole/mcp_server.py"
      ]
    }
  }
}
```
