#!/usr/bin/env python3
"""
Universal, zero-dependency Model Context Protocol (MCP) stdio server and shared
smart tool middleware for Satisfactory's AIConsole mod (http://127.0.0.1:8897).

Designed to give ANY LLM (frontier or small local models via Ollama, LM Studio,
vLLM, Claude, Gemini, GPT, etc.) a reliable, forgiving, self-correcting interface
to all 69 AIConsole endpoints using only the Python 3 standard library.
"""

import difflib
import json
import os
import sys
import threading
import urllib.error
import urllib.request

from workflows import WORKFLOWS, default_mcp_call, run_workflow

_HTTP_LOCK = threading.Lock()

BASE_URL = os.environ.get("AI_CONSOLE_URL", "http://127.0.0.1:8897").rstrip("/")
MAX_RESPONSE_CHARS = int(os.environ.get("AI_CONSOLE_MAX_CHARS", "16000"))
COMPACT_MODE = os.environ.get("AI_CONSOLE_COMPACT", "0").strip().lower() in ("1", "true", "yes")
COMPACT_TOOL_NAMES = {
    "world_snapshot", "survey_resources", "build_power_plant", "mine_to_factory",
    "build_phase1_smart_plating", "diagnose_area", "safe_build", "factory_control",
    "progression_and_research",
}

KNOWN_PATHS = [
    "/help", "/set_recipe", "/blueprints", "/blueprint/create", "/blueprint/place",
    "/build_station", "/set_timetable", "/build_signal", "/build_curved_track",
    "/rail_status", "/rerail_train", "/remove_trains", "/build_straight_track",
    "/build_turnaround", "/set_platform_mode", "/add_cargo", "/spawn_train",
    "/set_sign", "/rename_station", "/set_color", "/tracks", "/dismantle_by_id",
    "/rebuild_rail_graph", "/train_control", "/build_pipe", "/build_hypertube",
    "/build_lift", "/set_splitter_rules", "/set_overclock", "/inventory_at",
    "/drone_ports", "/power_switches", "/save_game", "/capture_view",
    "/factory_audit", "/set_standby", "/pipe_network", "/set_valve_flow",
    "/build_extractor", "/clear_foliage", "/set_docking_rules", "/transfer_inventory",
    "/progression", "/dimensional_depot", "/wheeled_vehicles", "/set_production_boost",
    "/progression_action", "/power_diagnostics", "/inspect_belts", "/portals",
    "/lights", "/vehicle_control", "/depot_transfer", "/player_inventory",
    "/map_markers", "/radar_towers", "/time_of_day", "/mam_research",
    "/awesome_sink", "/world_collectibles", "/swatches_and_materials",
    "/fluid_buffers", "/player_and_rules", "/creatures", "/truck_autopilot",
    "/players", "/exec_console", "/ai_pioneer", "/move_player",
]

SPATIAL_PATHS = {
    "/set_recipe", "/blueprint/create", "/blueprint/place", "/build_station",
    "/build_signal", "/set_platform_mode", "/add_cargo", "/spawn_train",
    "/set_sign", "/set_color", "/tracks", "/build_lift", "/set_splitter_rules",
    "/set_overclock", "/inventory_at", "/factory_audit", "/set_standby",
    "/pipe_network", "/set_valve_flow", "/build_extractor", "/clear_foliage",
    "/transfer_inventory", "/set_production_boost", "/power_diagnostics",
    "/inspect_belts", "/lights", "/world_collectibles", "/fluid_buffers",
    "/creatures",
}

# Flat, zero-nesting workflow tools (best for 4B-8B local models on blind prompts!)
# plus domain-grouped tools for all 69 AIConsole endpoints.
TOOLS = [
    {
        "name": "world_snapshot",
        "description": "Inspect the live Satisfactory save in one call: player position, power grids, trains, and Space Elevator game phase.",
        "inputSchema": {"type": "object", "properties": {}},
    },
    {
        "name": "survey_resources",
        "description": "Find the nearest resource nodes (Iron, Copper, Coal, Limestone, etc.) and recommend a flat_z elevation for building.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "resource": {"type": "string", "description": "Resource name, e.g. 'Iron', 'Copper', 'Coal', 'Limestone'."},
                "radius_m": {"type": "number", "description": "Search radius in meters (default 500)."},
            },
            "required": ["resource"],
        },
    },
    {
        "name": "build_power_plant",
        "description": "Build a flat foundation pad, place and fuel Biomass Burners with Solid Biofuel, and wire them to Power Poles.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "x": {"type": "number", "description": "X coordinate in meters."},
                "y": {"type": "number", "description": "Y coordinate in meters."},
                "z": {"type": "number", "description": "Z coordinate in meters."},
                "count": {"type": "integer", "description": "Number of Biomass Burners (1-12, default 4)."},
            },
            "required": ["x", "y", "z"],
        },
    },
    {
        "name": "mine_to_factory",
        "description": "Build a complete automated production line at a resource node: 1) Miner -> 2) Flat foundations & Input Storage -> 3) Factory machines + recipe + power pole -> 4) Output Storage.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "x": {"type": "number", "description": "Resource node X in meters."},
                "y": {"type": "number", "description": "Resource node Y in meters."},
                "z": {"type": "number", "description": "Resource node Z in meters."},
                "miner_type": {"type": "string", "enum": ["miner_mk1", "miner_mk2", "miner_mk3"], "description": "Miner tier (default miner_mk1)."},
                "machine": {"type": "string", "enum": ["smelter", "constructor", "assembler", "foundry", "refinery"], "description": "Factory machine type (default smelter)."},
                "count": {"type": "integer", "description": "Number of machines (1-8, default 2)."},
                "recipe": {"type": "string", "description": "Recipe product name, e.g. 'Iron Ingot', 'Copper Ingot', 'Iron Plate'."},
                "belt_mk": {"type": "integer", "description": "Conveyor belt tier 1-6 (default 2)."},
                "label": {"type": "string", "description": "Optional map marker name."},
            },
            "required": ["x", "y", "z", "machine", "recipe"],
        },
    },
    {
        "name": "build_phase1_smart_plating",
        "description": "Build a complete automated Phase 1 Smart Plating factory near Iron Ore nodes (flat concrete deck, 8 fueled Biomass Burners, Iron Miners, 4 Smelters, 6 Constructors, Reinforced Iron Plate + Rotor + Smart Plating Assemblers, Output Storage, and Space Elevator belted in).",
        "inputSchema": {
            "type": "object",
            "properties": {
                "x": {"type": "number", "description": "Iron node center X in meters."},
                "y": {"type": "number", "description": "Iron node center Y in meters."},
                "z": {"type": "number", "description": "Iron node center Z in meters."},
                "boost": {"type": "number", "description": "Production boost multiplier 1.0-2.0 (default 2.0)."},
            },
            "required": ["x", "y", "z"],
        },
    },
    {
        "name": "diagnose_area",
        "description": "Audit idle/unpowered machines, mixed belts, and pipe issues around (x, y, z).",
        "inputSchema": {
            "type": "object",
            "properties": {
                "x": {"type": "number"},
                "y": {"type": "number"},
                "z": {"type": "number"},
                "radius_m": {"type": "number", "description": "Radius in meters (default 150)."},
            },
        },
    },
    {
        "name": "smart_workflow",
        "description": (
            "Run a high-level one-shot workflow combining multiple AIConsole (+ SatisfactoryMCP) calls. "
            "Workflows: 'world_snapshot' (full save overview), 'survey_resources' (find nearest Iron/Copper/Coal nodes + recommended flat_z), "
            "'build_power_plant' (lay flat pad + build & fuel Biomass Burners + wire Power Poles), "
            "'diagnose_area' (idle/unpowered machines, mixed belts, pipe issues), "
            "'mine_to_factory' (1: install miner -> 2: flat pad + input storage -> 3: deploy factory + recipe + power -> 4: output storage), "
            "'daylight_screenshot' (noon PNG capture), 'safe_backup' (timestamped save)."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "workflow": {
                    "type": "string",
                    "enum": list(WORKFLOWS.keys()),
                },
                "x": {"type": "number", "description": "Optional center/node X in meters (defaults to player X)."},
                "y": {"type": "number", "description": "Optional center/node Y in meters (defaults to player Y)."},
                "z": {"type": "number", "description": "Optional center/node Z in meters (defaults to player Z)."},
                "radius_m": {"type": "number", "description": "Optional radius in meters (default 150)."},
                "params": {"type": "object", "description": "Workflow parameters (e.g. for mine_to_factory: yaw, miner_type, storage_type, machine, count, recipe, blueprint, belt_mk, clock_pct, add_shards, place_foundations, wire_power, label, dry_run)."},
            },
            "required": ["workflow"],
        },
    },
    {
        "name": "rail_network",
        "description": (
            "Inspect or control Satisfactory's rail network & trains. "
            "Use action='status' first to inspect signals, derailments, and train states."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {
                    "type": "string",
                    "enum": [
                        "status", "tracks", "rebuild_graph", "train_control",
                        "rerail", "remove_trains", "set_timetable", "set_docking_rules",
                        "spawn_train", "build_station", "add_cargo", "set_platform_mode",
                        "rename_station", "build_signal", "build_straight_track",
                        "build_curved_track", "build_turnaround",
                    ],
                },
                "params": {
                    "type": "object",
                    "description": "Action parameters in meters (e.g. {train, stops}, {x, y, z, radius_m}, {from_x..z, to_x..z}).",
                },
            },
            "required": ["action"],
        },
    },
    {
        "name": "factory_control",
        "description": (
            "Audit and tune factories in a region (coordinates in meters; x,y,z default to player position if omitted). "
            "Actions: audit, set_recipe, set_overclock, set_production_boost, set_standby, inspect_belts."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {
                    "type": "string",
                    "enum": ["audit", "set_recipe", "set_overclock", "set_production_boost", "set_standby", "inspect_belts"],
                },
                "x": {"type": "number", "description": "Center X in meters (defaults to player X)."},
                "y": {"type": "number", "description": "Center Y in meters (defaults to player Y)."},
                "z": {"type": "number", "description": "Center Z in meters (defaults to player Z)."},
                "radius_m": {"type": "number", "description": "Search radius in meters (default 100)."},
                "params": {"type": "object", "description": "Extra fields (e.g. recipe, clock_pct, add_shards, boost, add_somersloops, paused, only_idle, only_mixed)."},
            },
            "required": ["action"],
        },
    },
    {
        "name": "build_logistics",
        "description": (
            "Build logistics, extractors, and native blueprints, or dismantle by actor ID. "
            "Actions: build_pipe, build_hypertube, build_lift, build_extractor, set_splitter_rules, "
            "list_blueprints, create_blueprint, place_blueprint, dismantle_by_id."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {
                    "type": "string",
                    "enum": [
                        "build_pipe", "build_hypertube", "build_lift", "build_extractor",
                        "set_splitter_rules", "list_blueprints", "create_blueprint",
                        "place_blueprint", "dismantle_by_id",
                    ],
                },
                "params": {"type": "object", "description": "Action parameters in meters."},
            },
            "required": ["action"],
        },
    },
    {
        "name": "power_and_fluids",
        "description": (
            "Inspect/control power grids, priority switches, generators, unpowered machines, wires, pipes, valves, and fluid buffers."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {
                    "type": "string",
                    "enum": ["power_switches", "power_diagnostics", "pipe_network", "set_valve_flow", "fluid_buffers"],
                },
                "x": {"type": "number"},
                "y": {"type": "number"},
                "z": {"type": "number"},
                "radius_m": {"type": "number"},
                "params": {"type": "object", "description": "Extra fields (e.g. flow_limit_m3_min, action:'flush_network'|'toggle'|'set_priority', include_wires)."},
            },
            "required": ["action"],
        },
    },
    {
        "name": "transport_and_portals",
        "description": "List or control Drone Ports, Truck Stations, wheeled vehicles (autopilot/unstuck/path nodes), and 1.0 Portals.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {
                    "type": "string",
                    "enum": ["drone_ports", "wheeled_vehicles", "vehicle_control", "truck_autopilot", "portals"],
                },
                "params": {"type": "object", "description": "Sub-action and parameters (e.g. {action:'pair', port, target}, {vehicle, enabled})."},
            },
            "required": ["action"],
        },
    },
    {
        "name": "inventory_and_depot",
        "description": "Inspect or transfer items in buildable inventories, Dimensional Depot, or player inventory/equipment.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {
                    "type": "string",
                    "enum": ["inventory_at", "transfer_inventory", "dimensional_depot", "depot_transfer", "player_inventory"],
                },
                "params": {"type": "object", "description": "Parameters (e.g. {x,y,z,radius_m,action:'add'|'remove'|'clear',item,count})."},
            },
            "required": ["action"],
        },
    },
    {
        "name": "progression_and_research",
        "description": "Read or advance HUB milestones, Space Elevator phases, MAM research, Hard Drives, and AWESOME Sink/Shop.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {
                    "type": "string",
                    "enum": ["progression", "progression_action", "mam_research", "awesome_sink"],
                },
                "params": {"type": "object"},
            },
            "required": ["action"],
        },
    },
    {
        "name": "world_and_environment",
        "description": "Locate collectibles (slugs/spheres/somersloops/drop pods), clear foliage, control lights, map markers, radar towers, time of day, or creatures.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {
                    "type": "string",
                    "enum": ["world_collectibles", "clear_foliage", "lights", "map_markers", "radar_towers", "time_of_day", "creatures"],
                },
                "x": {"type": "number"},
                "y": {"type": "number"},
                "z": {"type": "number"},
                "radius_m": {"type": "number"},
                "params": {"type": "object", "description": "Extra fields (e.g. hours:12, type:'somersloop', action:'add'|'kill'|'set')."},
            },
            "required": ["action"],
        },
    },
    {
        "name": "customize_and_signs",
        "description": "Edit signs, paint buildables, edit the 16 global Color Swatches, or swap foundation/wall materials (Concrete, Asphalt, Glass, etc.).",
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {
                    "type": "string",
                    "enum": ["set_sign", "set_color", "swatches_and_materials"],
                },
                "x": {"type": "number"},
                "y": {"type": "number"},
                "z": {"type": "number"},
                "radius_m": {"type": "number"},
                "params": {"type": "object"},
            },
            "required": ["action"],
        },
    },
    {
        "name": "ai_pioneer",
        "description": (
            "Control the visible transient AI Pioneer companion avatar in the world. "
            "Actions: status, spawn, follow, move, stop, despawn."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {"type": "string", "enum": ["status", "spawn", "follow", "move", "stop", "despawn"]},
                "x": {"type": "number"},
                "y": {"type": "number"},
                "z": {"type": "number"},
                "speed_m_s": {"type": "number", "description": "Movement speed in m/s (default 25)."},
                "status_text": {"type": "string", "description": "Overhead status text shown on nameplate."},
                "label": {"type": "string", "description": "Nameplate title (default 'AI')."},
                "waypoints": {"type": "array", "items": {"type": "object"}},
            },
            "required": ["action"],
        },
    },
    {
        "name": "player_and_camera",
        "description": "List/teleport players, smoothly move local player, capture PNG screenshots, heal/set game rules, or save the game.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {
                    "type": "string",
                    "enum": ["players", "move_player", "capture_view", "player_and_rules", "save_game"],
                },
                "params": {"type": "object", "description": "Parameters (e.g. {x,y,z,yaw,pitch,filename}, {name:'autosave'}, {action:'heal'})."},
            },
            "required": ["action"],
        },
    },
    {
        "name": "console_command",
        "description": "Execute any Unreal Engine console command inside Satisfactory.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "cmd": {"type": "string", "description": "Console command string."},
            },
            "required": ["cmd"],
        },
    },
    {
        "name": "console_help",
        "description": "Fetch the full self-documenting list of all 69 AIConsole HTTP routes and parameter schemas.",
        "inputSchema": {"type": "object", "properties": {}},
    },
    {
        "name": "safe_build",
        "description": (
            "Crash-safe, serialized builder for foundations, machines, storages, belts, wires, dismantles, and machine status. "
            "Automatically blocks crash-prone routes (use factory_control for set_recipe). "
            "Actions: build, build_many, build_belt, wire, dismantle, get_machine_status, get_ground_z, get_resource_nodes, set_phase."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "action": {
                    "type": "string",
                    "enum": [
                        "build", "build_many", "build_belt", "wire", "dismantle",
                        "get_machine_status", "get_ground_z", "get_resource_nodes", "set_phase",
                    ],
                },
                "params": {
                    "type": "object",
                    "description": "Action parameters in meters (e.g. build:{query,x,y,z,yaw,flat_z,grid}, build_belt:{query,from_x..z,to_x..z,mode,radius_m}, wire:{x1..z1,x2..z2}, set_phase:{index}).",
                },
            },
            "required": ["action"],
        },
    },
    {
        "name": "console_call",
        "description": "Direct fallback to call any of the 69 AIConsole endpoints by path (e.g. '/rail_status').",
        "inputSchema": {
            "type": "object",
            "properties": {
                "path": {"type": "string", "description": "Endpoint path starting with '/'."},
                "method": {"type": "string", "enum": ["GET", "POST"]},
                "body": {"type": "object"},
            },
            "required": ["path"],
        },
    },
]


def _coerce_dict(val) -> dict:
    """Forgiving parser: accepts dicts OR stringified JSON objects from smaller LLMs."""
    if isinstance(val, dict):
        return dict(val)
    if isinstance(val, str):
        s = val.strip()
        if s.startswith("{"):
            try:
                parsed = json.loads(s)
                if isinstance(parsed, dict):
                    return parsed
            except json.JSONDecodeError:
                pass
    return {}


def _get_player_pos() -> tuple[float, float, float] | None:
    try:
        raw = raw_http_call("/players", "GET", None)
        data = json.loads(raw)
        players = data.get("players") or []
        for p in players:
            if p.get("isLocal") and "x" in p:
                return float(p["x"]), float(p["y"]), float(p["z"])
        if players and "x" in players[0]:
            return float(players[0]["x"]), float(players[0]["y"]), float(players[0]["z"])
    except Exception:
        pass
    return None


def _normalize_body(path: str, body: dict | None) -> dict | None:
    if body is None:
        return None
    b = dict(body)
    # Normalize common alias mistakes made by LLMs
    if "radius" in b and "radius_m" not in b:
        b["radius_m"] = b.pop("radius")
    if "clock" in b and "clock_pct" not in b:
        b["clock_pct"] = b.pop("clock")
    if "speed" in b and "speed_m_s" not in b:
        b["speed_m_s"] = b.pop("speed")
    for pos_key in ("pos", "position", "location"):
        if pos_key in b and "x" not in b:
            pv = b.pop(pos_key)
            if isinstance(pv, (list, tuple)) and len(pv) >= 3:
                b["x"], b["y"], b["z"] = pv[0], pv[1], pv[2]
            elif isinstance(pv, dict) and "x" in pv:
                b["x"], b["y"], b["z"] = pv.get("x", 0), pv.get("y", 0), pv.get("z", 0)
    # Auto-fill player coordinates for spatial endpoints if omitted
    if path in SPATIAL_PATHS and not ("x" in b and "y" in b and "z" in b):
        pos = _get_player_pos()
        if pos is not None:
            b.setdefault("x", round(pos[0], 2))
            b.setdefault("y", round(pos[1], 2))
            b.setdefault("z", round(pos[2], 2))
    return b


def raw_http_call(path: str, method: str = "GET", body: dict | None = None) -> str:
    if not path.startswith("/"):
        path = "/" + path
    if path not in KNOWN_PATHS:
        close = difflib.get_close_matches(path, KNOWN_PATHS, n=3, cutoff=0.5)
        return json.dumps({
            "ok": False,
            "error": f"Unknown endpoint '{path}'",
            "didYouMean": close,
            "hint": "Call console_help to see all 69 valid routes.",
        })
    body = _normalize_body(path, body)
    url = BASE_URL + path
    data = None
    headers = {}
    if body is not None:
        data = json.dumps(body).encode("utf-8")
        headers["Content-Type"] = "application/json"
        if method == "GET":
            method = "POST"
    req = urllib.request.Request(url, data=data, headers=headers, method=method)
    with _HTTP_LOCK:
        try:
            with urllib.request.urlopen(req, timeout=30) as resp:
                text = resp.read().decode("utf-8", errors="replace")
                if len(text) > MAX_RESPONSE_CHARS:
                    text = text[:MAX_RESPONSE_CHARS] + f'\n... [truncated {len(text) - MAX_RESPONSE_CHARS} chars; pass a smaller limit or radius_m]'
                return text
        except urllib.error.HTTPError as e:
            err_body = e.read().decode("utf-8", errors="replace")
            return json.dumps({"ok": False, "status": e.code, "error": err_body or str(e)})
        except Exception as e:
            return json.dumps({
                "ok": False,
                "error": f"Failed to reach {url}: {e}",
                "hint": "Ensure Satisfactory is running with the AIConsole mod loaded.",
            })


def _merge_spatial(args: dict) -> dict:
    body = _coerce_dict(args.get("params"))
    for k in ("x", "y", "z", "radius_m"):
        if k in args and args[k] is not None:
            body[k] = args[k]
    return body


def dispatch_tool(name: str, raw_args) -> str:
    args = _coerce_dict(raw_args)

    # Direct flat workflow tools (zero-nesting, optimal for 4B-8B local models)
    if name in ("world_snapshot", "survey_resources", "build_power_plant", "mine_to_factory", "build_phase1_smart_plating", "diagnose_area"):
        wf_params = dict(args)
        if name in ("survey_resources", "build_power_plant", "build_phase1_smart_plating", "diagnose_area") and not ("x" in wf_params and "y" in wf_params):
            pos = _get_player_pos()
            if pos is not None:
                wf_params.setdefault("x", round(pos[0], 2))
                wf_params.setdefault("y", round(pos[1], 2))
                wf_params.setdefault("z", round(pos[2], 2))
        return run_workflow(name, raw_http_call, wf_params)

    if name == "smart_workflow":
        wf_name = str(args.get("workflow", "")).strip()
        if not wf_name:
            return json.dumps({
                "ok": False,
                "error": "Missing required 'workflow' parameter for smart_workflow.",
                "availableWorkflows": list(WORKFLOWS.keys()),
                "hint": "Did you mean progression_and_research, factory_control, or safe_build?",
            })
        wf_params = _merge_spatial(args)
        if wf_name in ("survey_resources", "build_power_plant", "diagnose_area") and not ("x" in wf_params and "y" in wf_params):
            pos = _get_player_pos()
            if pos is not None:
                wf_params.setdefault("x", round(pos[0], 2))
                wf_params.setdefault("y", round(pos[1], 2))
                wf_params.setdefault("z", round(pos[2], 2))
        return run_workflow(wf_name, raw_http_call, wf_params)

    if name == "safe_build":
        act = str(args.get("action", "get_machine_status"))
        p = _coerce_dict(args.get("params"))
        # Normalize common LLM argument aliases so smaller models succeed on try 1
        if act in ("build", "build_belt") and "query" not in p:
            for alias in ("buildable", "belt_class", "name", "type"):
                if alias in p:
                    p["query"] = p.pop(alias)
                    break
        if act == "dismantle" and "radius_m" in p and "radius" not in p:
            p["radius"] = p.pop("radius_m")
        if act == "set_phase" and "phase" in p and "index" not in p:
            p["index"] = p.pop("phase")
        if act in ("get_machine_status", "get_resource_nodes"):
            if "x" in p and "near_x" not in p:
                p["near_x"] = p.pop("x")
            if "y" in p and "near_y" not in p:
                p["near_y"] = p.pop("y")
            if "z" in p and "near_z" not in p:
                p["near_z"] = p.pop("z")
            if "radius" in p and "radius_m" not in p:
                p["radius_m"] = p.pop("radius")
            if "near_x" not in p:
                pos = _get_player_pos()
                if pos is not None:
                    p["near_x"], p["near_y"], p["near_z"] = round(pos[0], 2), round(pos[1], 2), round(pos[2], 2)
        return json.dumps(default_mcp_call(act, p))

    if name == "console_help" or name == "satisfactory_console_help":
        return raw_http_call("/help", "GET", None)

    if name == "console_call" or name == "satisfactory_console_call":
        path = str(args.get("path", "/help"))
        body = _coerce_dict(args.get("body")) if args.get("body") is not None else None
        method = str(args.get("method") or ("POST" if body is not None else "GET")).upper()
        return raw_http_call(path, method, body)

    if name == "console_command":
        return raw_http_call("/exec_console", "POST", {"cmd": str(args.get("cmd", ""))})

    if name == "ai_pioneer":
        act = str(args.get("action", "status"))
        if act == "status" and not args.get("status_text"):
            return raw_http_call("/ai_pioneer", "GET", None)
        body = {"action": act}
        for k in ("x", "y", "z", "speed_m_s", "label", "waypoints"):
            if k in args and args[k] is not None:
                body[k] = args[k]
        if args.get("status_text"):
            body["status" if act == "move" else "text"] = args["status_text"]
        return raw_http_call("/ai_pioneer", "POST", body)

    if name == "rail_network":
        act = str(args.get("action", "status"))
        p = _coerce_dict(args.get("params"))
        mapping = {
            "status": ("/rail_status", "GET"),
            "tracks": ("/tracks", "POST" if p else "GET"),
            "rebuild_graph": ("/rebuild_rail_graph", "POST"),
            "train_control": ("/train_control", "POST"),
            "rerail": ("/rerail_train", "POST"),
            "remove_trains": ("/remove_trains", "POST"),
            "set_timetable": ("/set_timetable", "POST"),
            "set_docking_rules": ("/set_docking_rules", "POST"),
            "spawn_train": ("/spawn_train", "POST"),
            "build_station": ("/build_station", "POST"),
            "add_cargo": ("/add_cargo", "POST"),
            "set_platform_mode": ("/set_platform_mode", "POST"),
            "rename_station": ("/rename_station", "POST"),
            "build_signal": ("/build_signal", "POST"),
            "build_straight_track": ("/build_straight_track", "POST"),
            "build_curved_track": ("/build_curved_track", "POST"),
            "build_turnaround": ("/build_turnaround", "POST"),
        }
        if act not in mapping:
            return json.dumps({"ok": False, "error": f"Unknown rail_network action '{act}'", "valid": list(mapping.keys())})
        path, method = mapping[act]
        return raw_http_call(path, method, p if method == "POST" else None)

    if name == "factory_control":
        act = str(args.get("action", "audit"))
        body = _merge_spatial(args)
        mapping = {
            "audit": "/factory_audit",
            "set_recipe": "/set_recipe",
            "set_overclock": "/set_overclock",
            "set_production_boost": "/set_production_boost",
            "set_standby": "/set_standby",
            "inspect_belts": "/inspect_belts",
        }
        if act not in mapping:
            return json.dumps({"ok": False, "error": f"Unknown factory_control action '{act}'", "valid": list(mapping.keys())})
        return raw_http_call(mapping[act], "POST", body)

    if name == "build_logistics":
        act = str(args.get("action", "list_blueprints"))
        p = _coerce_dict(args.get("params"))
        mapping = {
            "build_pipe": ("/build_pipe", "POST"),
            "build_hypertube": ("/build_hypertube", "POST"),
            "build_lift": ("/build_lift", "POST"),
            "build_extractor": ("/build_extractor", "POST"),
            "set_splitter_rules": ("/set_splitter_rules", "POST"),
            "list_blueprints": ("/blueprints", "GET"),
            "create_blueprint": ("/blueprint/create", "POST"),
            "place_blueprint": ("/blueprint/place", "POST"),
            "dismantle_by_id": ("/dismantle_by_id", "POST"),
        }
        if act not in mapping:
            return json.dumps({"ok": False, "error": f"Unknown build_logistics action '{act}'", "valid": list(mapping.keys())})
        path, method = mapping[act]
        return raw_http_call(path, method, p if method == "POST" else None)

    if name == "power_and_fluids":
        act = str(args.get("action", "power_switches"))
        body = _merge_spatial(args)
        path = "/" + act
        method = "POST" if body else "GET"
        return raw_http_call(path, method, body if body else None)

    if name in ("transport_and_portals", "inventory_and_depot", "progression_and_research", "player_and_camera"):
        act = str(args.get("action", ""))
        p = _coerce_dict(args.get("params"))
        path = "/" + act
        method = "POST" if p else "GET"
        return raw_http_call(path, method, p if p else None)

    if name in ("world_and_environment", "customize_and_signs"):
        act = str(args.get("action", ""))
        body = _merge_spatial(args)
        path = "/" + act
        method = "POST" if body else "GET"
        return raw_http_call(path, method, body if body else None)

    return json.dumps({"ok": False, "error": f"Unknown tool '{name}'"})


def send_msg(obj: dict) -> None:
    sys.stdout.write(json.dumps(obj) + "\n")
    sys.stdout.flush()


def handle_request(msg: dict) -> None:
    req_id = msg.get("id")
    method = msg.get("method", "")
    params = msg.get("params") or {}

    if method == "initialize":
        send_msg({
            "jsonrpc": "2.0",
            "id": req_id,
            "result": {
                "protocolVersion": params.get("protocolVersion", "2024-11-05"),
                "capabilities": {"tools": {}},
                "serverInfo": {"name": "ai-satisfactory-console", "version": "2.0.0"},
            },
        })
    elif method == "notifications/initialized":
        return
    elif method == "ping":
        send_msg({"jsonrpc": "2.0", "id": req_id, "result": {}})
    elif method == "tools/list":
        active_tools = [t for t in TOOLS if t["name"] in COMPACT_TOOL_NAMES] if COMPACT_MODE else TOOLS
        send_msg({"jsonrpc": "2.0", "id": req_id, "result": {"tools": active_tools}})
    elif method == "tools/call":
        name = params.get("name", "")
        text = dispatch_tool(name, params.get("arguments") or {})
        send_msg({
            "jsonrpc": "2.0",
            "id": req_id,
            "result": {"content": [{"type": "text", "text": text}]},
        })
    elif req_id is not None:
        send_msg({
            "jsonrpc": "2.0",
            "id": req_id,
            "error": {"code": -32601, "message": f"Method not found: {method}"},
        })


def main() -> None:
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            msg = json.loads(line)
        except json.JSONDecodeError:
            continue
        handle_request(msg)


if __name__ == "__main__":
    main()
