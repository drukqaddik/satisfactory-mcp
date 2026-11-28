#!/usr/bin/env python3
"""
Modular one-shot composite workflows for Satisfactory's AIConsole.

Each workflow combines multiple AIConsole HTTP calls into a single high-signal
JSON response so any LLM (frontier or small local model) can diagnose, inspect,
or act accurately in one turn.

Add new workflows by registering a function in WORKFLOWS.
"""

import datetime
import json
import math
import os
import threading
import urllib.error
import urllib.request
from typing import Callable

# Serialize all SatisfactoryMCP calls so parallel LLM tool invocations never
# race the Unreal game thread.
_MCP_LOCK = threading.Lock()

# SatisfactoryMCP tools known to crash the game engine — blocked here with
# automatic guidance to AIConsole's crash-safe equivalents.
_BLOCKED_MCP_TOOLS = {
    "set_recipe": "Crashes in UFGInventoryComponent::Empty(). Use AIConsole POST /set_recipe instead.",
    "list_storages": "Crashes on null storage inventory. Use AIConsole POST /inventory_at instead.",
    "clear_belts": "Crashes on belt chain mutation. Use AIConsole /inspect_belts or dismantle instead.",
}


def _find_mcp_token() -> str:
    env_tok = os.environ.get("SATISFACTORY_MCP_TOKEN", "").strip()
    if env_tok:
        return env_tok
    candidates = [
        os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "SatisfactoryMCP", "mcp_token.txt"),
        os.path.expanduser("~/.var/app/com.valvesoftware.Steam/.local/share/Steam/steamapps/common/Satisfactory/FactoryGame/Mods/SatisfactoryMCP/mcp_token.txt"),
    ]
    for p in candidates:
        if os.path.isfile(p):
            try:
                with open(p, "r", encoding="utf-8") as f:
                    tok = f.read().strip()
                if tok:
                    return tok
            except Exception:
                pass
    return ""


def default_mcp_call(tool_name: str, arguments: dict) -> dict:
    """Call SatisfactoryMCP's native JSON-RPC endpoint (http://127.0.0.1:8898/mcp) safely and serially."""
    if tool_name in _BLOCKED_MCP_TOOLS:
        return {"ok": False, "blocked": True, "error": f"Blocked unsafe SatisfactoryMCP tool '{tool_name}': {_BLOCKED_MCP_TOOLS[tool_name]}"}
    if tool_name == "give_item" and any(k in arguments for k in ("x", "y", "z")):
        return {"ok": False, "blocked": True, "error": "Blocked unsafe give_item with storage coordinates. Use AIConsole POST /transfer_inventory instead."}

    url = os.environ.get("SATISFACTORY_MCP_URL", "http://127.0.0.1:8898/mcp")
    token = _find_mcp_token()
    payload = {
        "jsonrpc": "2.0",
        "id": 1,
        "method": "tools/call",
        "params": {"name": tool_name, "arguments": arguments},
    }
    headers = {"Content-Type": "application/json"}
    if token:
        headers["Authorization"] = f"Bearer {token}"
    req = urllib.request.Request(url, data=json.dumps(payload).encode("utf-8"), headers=headers, method="POST")
    with _MCP_LOCK:
        try:
            with urllib.request.urlopen(req, timeout=30) as resp:
                data = json.loads(resp.read().decode("utf-8", errors="replace"))
            result = data.get("result") or {}
            content = result.get("content") or []
            if content and isinstance(content[0], dict) and "text" in content[0]:
                parsed = _safe_json(content[0]["text"])
                is_ok = (not result.get("isError", False)) and ("error" not in parsed)
                parsed.setdefault("ok", is_ok)
                if not is_ok:
                    parsed["ok"] = False
                return parsed
            return {"ok": "error" not in data, "result": data}
        except urllib.error.HTTPError as e:
            return {"ok": False, "error": f"SatisfactoryMCP HTTP {e.code}: {e.read().decode('utf-8', errors='replace')}"}
        except Exception as e:
            return {"ok": False, "error": f"SatisfactoryMCP unreachable at {url}: {e}"}


def _safe_json(raw: str) -> dict:
    try:
        data = json.loads(raw)
        return data if isinstance(data, dict) else {"raw": data}
    except Exception:
        return {"ok": False, "raw": raw}


def wf_world_snapshot(call_fn: Callable, params: dict) -> dict:
    """Compact 1-call executive overview of the entire Satisfactory save."""
    players = _safe_json(call_fn("/players", "GET", None))
    rail = _safe_json(call_fn("/rail_status", "GET", None))
    power = _safe_json(call_fn("/power_switches", "GET", None))
    prog = _safe_json(call_fn("/progression", "GET", None))
    pioneer = _safe_json(call_fn("/ai_pioneer", "GET", None))

    # Player summary
    local_player = None
    for p in players.get("players") or []:
        if p.get("isLocal") or local_player is None:
            local_player = {
                "name": p.get("playerName"),
                "x": round(float(p.get("x", 0)), 1),
                "y": round(float(p.get("y", 0)), 1),
                "z": round(float(p.get("z", 0)), 1),
                "health": p.get("health"),
            }

    # Power summary across all grids
    grids = power.get("powerGrids") or []
    prod_mw = round(sum(float(g.get("powerProducedMW", 0)) for g in grids), 1)
    cons_mw = round(sum(float(g.get("powerConsumedMW", 0)) for g in grids), 1)
    cap_mw = round(sum(float(g.get("powerCapacityMW", 0)) for g in grids), 1)
    batt_mwh = round(sum(float(g.get("batteryStoreMWh", 0)) for g in grids), 1)

    # Rail summary
    trains = rail.get("trains") or []
    derailed = [t.get("name") for t in trains if t.get("isDerailed") or "Derailed" in str(t.get("status", ""))]
    unreachable = [t.get("name") for t in trains if "Unreachable" in str(t.get("selfDrivingError", ""))]

    return {
        "ok": True,
        "workflow": "world_snapshot",
        "player": local_player,
        "power": {
            "gridCount": len(grids),
            "producedMW": prod_mw,
            "consumedMW": cons_mw,
            "capacityMW": cap_mw,
            "batteryStoreMWh": batt_mwh,
            "switches": len(power.get("switches") or []),
        },
        "rail": {
            "trainCount": len(trains),
            "derailedTrains": derailed[:10],
            "unreachableTrains": unreachable[:10],
            "signalSummary": rail.get("signalSummary") or rail.get("signalsSummary"),
        },
        "progression": {
            "gamePhase": prog.get("gamePhase"),
            "activeSchematic": prog.get("activeSchematic"),
            "highestTier": prog.get("highestPurchasedTier"),
            "awesomeCoupons": prog.get("awesomeCoupons"),
        },
        "aiPioneer": {
            "spawned": pioneer.get("spawned", False),
            "mode": pioneer.get("mode"),
            "status": pioneer.get("status"),
            "x": pioneer.get("x"),
            "y": pioneer.get("y"),
            "z": pioneer.get("z"),
        },
    }


def wf_diagnose_area(call_fn: Callable, params: dict) -> dict:
    """Audit factories, mixed belts, unpowered machines, and pipes in one region."""
    region = {}
    for k in ("x", "y", "z", "z_min", "z_max"):
        if k in params and params[k] is not None:
            region[k] = params[k]
    region["radius_m"] = float(params.get("radius_m", 150.0))

    audit = _safe_json(call_fn("/factory_audit", "POST", {**region, "only_idle": True, "limit": 50}))
    belts = _safe_json(call_fn("/inspect_belts", "POST", {**region, "only_mixed": True, "limit": 50}))
    pwr = _safe_json(call_fn("/power_diagnostics", "POST", {**region, "limit": 50}))
    pipes = _safe_json(call_fn("/pipe_network", "POST", {**region, "limit": 50}))

    issues = []
    if int(pwr.get("unpoweredCount", 0)) > 0:
        issues.append(f"{pwr['unpoweredCount']} unpowered machines in area")
    if int(belts.get("mixedBelts", 0)) > 0:
        issues.append(f"{belts['mixedBelts']} mixed-item conveyor belts (possible jam)")
    if int(audit.get("idle", 0)) > 0:
        issues.append(f"{audit['idle']} idle machines (out of {audit.get('total', 0)})")
    if int(audit.get("paused", 0)) > 0:
        issues.append(f"{audit['paused']} paused/standby machines")

    # Flag pumps exceeding headlift
    over_headlift = []
    for p in pipes.get("pumpsAndValves") or []:
        if float(p.get("headLiftPct", 0)) > 1.0:
            over_headlift.append({
                "name": p.get("name"),
                "x": p.get("x"), "y": p.get("y"), "z": p.get("z"),
                "headLiftM": p.get("headLiftM"), "maxHeadLiftM": p.get("maxHeadLiftM"),
            })
    if over_headlift:
        issues.append(f"{len(over_headlift)} pumps exceeding max head lift")

    return {
        "ok": True,
        "workflow": "diagnose_area",
        "radiusM": region["radius_m"],
        "issues": issues if issues else ["No issues detected in region"],
        "factories": {
            "total": audit.get("total", 0),
            "producing": audit.get("producing", 0),
            "idle": audit.get("idle", 0),
            "paused": audit.get("paused", 0),
            "avgProductivity": audit.get("avgProductivity", 0),
            "sampleIdle": (audit.get("factories") or [])[:10],
        },
        "belts": {
            "total": belts.get("totalBelts", 0),
            "mixed": belts.get("mixedBelts", 0),
            "empty": belts.get("emptyBelts", 0),
            "sampleMixed": (belts.get("belts") or [])[:10],
        },
        "power": {
            "unpoweredCount": pwr.get("unpoweredCount", 0),
            "sampleUnpowered": (pwr.get("unpoweredMachines") or [])[:10],
        },
        "fluids": {
            "pipeCount": pipes.get("pipeCount", 0),
            "pumpValveCount": pipes.get("pumpValveCount", 0),
            "overHeadLiftPumps": over_headlift[:10],
        },
    }


def wf_daylight_screenshot(call_fn: Callable, params: dict) -> dict:
    """Temporarily set noon daylight, capture a screenshot, and restore time of day."""
    prev_tod = _safe_json(call_fn("/time_of_day", "GET", None))
    prev_hours = prev_tod.get("hours")

    call_fn("/time_of_day", "POST", {"hours": float(params.get("hours", 12.0))})
    cap_body = {}
    for k in ("x", "y", "z", "yaw", "pitch", "filename", "show_ui"):
        if k in params and params[k] is not None:
            cap_body[k] = params[k]
    cap_body.setdefault("filename", f"ai_snap_{datetime.datetime.now().strftime('%Y%m%d_%H%M%S')}")
    cap = _safe_json(call_fn("/capture_view", "POST", cap_body))

    if prev_hours is not None and params.get("restore_time", True):
        call_fn("/time_of_day", "POST", {"hours": float(prev_hours)})

    return {
        "ok": bool(cap.get("ok")),
        "workflow": "daylight_screenshot",
        "path": cap.get("path"),
        "teleported": cap.get("teleported"),
        "restoredHours": prev_hours if params.get("restore_time", True) else None,
    }


def wf_safe_backup(call_fn: Callable, params: dict) -> dict:
    """Create a timestamped backup save before risky edits."""
    prefix = str(params.get("prefix", "ai_backup")).strip() or "ai_backup"
    stamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    save_name = f"{prefix}_{stamp}"
    res = _safe_json(call_fn("/save_game", "POST", {"name": save_name}))
    return {
        "ok": bool(res.get("ok")),
        "workflow": "safe_backup",
        "saveName": save_name,
        "result": res,
    }


MACHINE_ALIASES = {
    "smelter": ("Smelter", 10.0),
    "constructor": ("Constructor", 12.0),
    "assembler": ("Assembler", 14.0),
    "foundry": ("Foundry", 12.0),
    "refinery": ("Refinery", 14.0),
    "manufacturer": ("Manufacturer", 20.0),
}

STORAGE_ALIASES = {
    "storage_mk1": "Storage Container",
    "mk1": "Storage Container",
    "storage_mk2": "Industrial Storage Container",
    "mk2": "Industrial Storage Container",
    "industrial": "Industrial Storage Container",
}


def wf_mine_to_factory(call_fn: Callable, params: dict, mcp_fn: Callable | None = None) -> dict:
    """
    Crash-safe end-to-end production line workflow in the exact engine-safe order:
      1) Install Miner on the resource node via AIConsole /build_extractor (snaps to AFGResourceNode, skips boulders)
      2) Lay flat Foundations FIRST (flat_z, grid=8) so no machine ever sinks onto uneven terrain
      3) Place Input Storage (facing South +Y, yaw=0) & connect Miner -> Input Storage belt
      4) Deploy Factory (Blueprint or Machine array on foundations) & connect Input Storage -> Factory belt
      5) Set Recipe & Overclock via AIConsole /set_recipe & /set_overclock (NEVER SatisfactoryMCP set_recipe)
      6) Wire Power Pole sequentially to Miner + Machines & verify via /power_diagnostics
      7) Place Output Storage downstream & connect Factory -> Output Storage belt (+ optional map marker)
    """
    mcp = mcp_fn or default_mcp_call

    x = float(params.get("x", 0.0))
    y = float(params.get("y", 0.0))
    z = float(params.get("z", 0.0))
    # SatisfactoryMCP builds machines facing South (+Y) at yaw=0; default flow is +Y (yaw=90 in world math)
    flow_yaw = float(params.get("yaw", 90.0))
    rad = math.radians(flow_yaw)
    fwd_x, fwd_y = math.cos(rad), math.sin(rad)
    right_x, right_y = -math.sin(rad), math.cos(rad)

    miner_type = str(params.get("miner_type", "miner_mk1"))
    storage_key = str(params.get("storage_type", "storage_mk1")).lower()
    storage_query = STORAGE_ALIASES.get(storage_key, params.get("storage_type", "Storage Container"))
    machine_raw = str(params.get("machine", "smelter"))
    machine_query, default_spacing = MACHINE_ALIASES.get(machine_raw.lower(), (machine_raw, 10.0))
    blueprint = str(params.get("blueprint", "")).strip()
    count = max(1, min(8, int(params.get("count", 1))))
    spacing = float(params.get("spacing_m", default_spacing))
    recipe = str(params.get("recipe", "")).strip()
    belt_mk = max(1, min(6, int(params.get("belt_mk", 2))))
    belt_query = f"Conveyor Belt Mk.{belt_mk}"
    place_foundations = bool(params.get("place_foundations", True))
    wire_power = bool(params.get("wire_power", True))
    dry_run = bool(params.get("dry_run", False))
    label = str(params.get("label", "")).strip()

    def pt(fwd_m: float, right_m: float = 0.0, dz: float = 0.0, ox: float = x, oy: float = y, oz: float = z) -> tuple[float, float, float]:
        return (
            round(ox + fwd_x * fwd_m + right_x * right_m, 2),
            round(oy + fwd_y * fwd_m + right_y * right_m, 2),
            round(oz + dz, 2),
        )

    steps = []

    # --- STEP 1: Install Miner via AIConsole /build_extractor ---
    if dry_run:
        mx, my, mz = x, y, z
        steps.append({"step": "1_install_miner", "dryRun": True, "type": miner_type, "x": mx, "y": my, "z": mz, "yaw": flow_yaw})
    else:
        miner_res = _safe_json(call_fn("/build_extractor", "POST", {
            "type": miner_type, "x": x, "y": y, "z": z, "yaw": flow_yaw,
            "search_radius_m": float(params.get("search_radius_m", 30.0)),
        }))
        mx = float(miner_res.get("x", x))
        my = float(miner_res.get("y", y))
        mz = float(miner_res.get("z", z))
        steps.append({"step": "1_install_miner", "ok": bool(miner_res.get("ok")), "actor": miner_res.get("actor"), "x": mx, "y": my, "z": mz, "error": miner_res.get("error")})

    # Compute aligned coordinates relative to the snapped miner position
    pad_z = float(params.get("flat_z", round(mz + 2.0, 1)))
    deck_z = round(pad_z + 0.5, 2)
    port_z = round(deck_z + 1.0, 2)
    in_x, in_y, in_z = pt(16.0, 0.0, 0.0, mx, my, deck_z)
    fac_fwd = 34.0
    out_x, out_y, out_z = pt(52.0, 0.0, 0.0, mx, my, deck_z)
    pole_x, pole_y, pole_z = pt(24.0, -8.0, 0.0, mx, my, deck_z)

    machine_coords = []
    half = (count - 1) / 2.0
    for i in range(count):
        lat = (i - half) * spacing
        machine_coords.append(pt(fac_fwd, lat, 0.0, mx, my, deck_z))

    if dry_run:
        return {
            "ok": True,
            "workflow": "mine_to_factory",
            "dryRun": True,
            "layout": {
                "miner": {"type": miner_type, "x": mx, "y": my, "z": mz, "yaw": flow_yaw},
                "flatZ": pad_z,
                "inputStorage": {"query": storage_query, "x": in_x, "y": in_y, "z": in_z},
                "factory": (
                    {"blueprint": blueprint, "x": machine_coords[0][0], "y": machine_coords[0][1], "z": machine_coords[0][2]}
                    if blueprint else
                    {"query": machine_query, "count": count, "recipe": recipe, "positions": [{"x": p[0], "y": p[1], "z": p[2]} for p in machine_coords]}
                ),
                "outputStorage": {"query": storage_query, "x": out_x, "y": out_y, "z": out_z},
                "powerPole": {"x": pole_x, "y": pole_y, "z": pole_z} if wire_power else None,
                "beltQuery": belt_query,
            },
        }

    # --- STEP 2: Flat Foundation pad FIRST (prevents terrain-sink & uneven-floor errors) ---
    if place_foundations:
        f_items = []
        width_tiles = max(3, int(math.ceil((count * spacing + 16.0) / 8.0)))
        half_w = width_tiles // 2
        for df in (12.0, 20.0, 28.0, 36.0, 44.0, 52.0, 60.0):
            for dw in range(-half_w, half_w + 1):
                fx, fy, _ = pt(df, dw * 8.0, 0.0, mx, my, pad_z)
                f_items.append({"query": "Foundation", "x": fx, "y": fy, "z": pad_z, "yaw": 0, "grid": 8, "flat_z": pad_z})
        f_res = mcp("build_many", {"items": f_items})
        steps.append({"step": "2_foundations", "ok": int(f_res.get("built", 0)) > 0, "built": f_res.get("built", 0), "tiles": len(f_items)})

    # --- STEP 3: Setup Input Storage & connect Miner -> Input Storage ---
    in_res = mcp("build", {"query": storage_query, "x": in_x, "y": in_y, "z": in_z, "yaw": 0, "flat_z": pad_z})
    belt_in_res = mcp("build_belt", {
        "query": belt_query, "mode": "curve", "radius_m": 6,
        "from_x": mx, "from_y": my, "from_z": round(mz + 1.0, 2),
        "to_x": in_x, "to_y": in_y, "to_z": port_z,
    })
    steps.append({
        "step": "3_input_storage",
        "ok": bool(in_res.get("ok")),
        "storage": {"x": in_x, "y": in_y, "z": in_z},
        "beltOk": bool(belt_in_res.get("ok")),
    })

    # --- STEP 4: Deploy Factory (Blueprint OR Machine Array) + Belt ---
    if blueprint:
        bx, by, bz = pt(fac_fwd, 0.0, 0.0, mx, my, deck_z)
        bp_res = _safe_json(call_fn("/blueprint/place", "POST", {"name": blueprint, "x": bx, "y": by, "z": bz, "yaw": 0}))
        steps.append({"step": "4_deploy_factory_blueprint", "ok": bool(bp_res.get("ok")), "blueprint": blueprint, "x": bx, "y": by, "z": bz, "result": bp_res})
    else:
        built_machines = 0
        for (fx, fy, fz) in machine_coords:
            m_res = mcp("build", {"query": machine_query, "x": fx, "y": fy, "z": fz, "yaw": 0, "flat_z": pad_z})
            if m_res.get("ok"):
                built_machines += 1
        mid_x, mid_y, mid_z = machine_coords[len(machine_coords) // 2]
        belt_fac_res = mcp("build_belt", {
            "query": belt_query, "mode": "curve", "radius_m": 6,
            "from_x": in_x, "from_y": in_y, "from_z": port_z,
            "to_x": mid_x, "to_y": mid_y, "to_z": port_z,
        })
        # --- STEP 5: Set Recipe & Overclock via AIConsole (crash-safe) ---
        rec_res = None
        if recipe:
            rec_res = _safe_json(call_fn("/set_recipe", "POST", {
                "recipe": recipe, "x": mid_x, "y": mid_y, "z": mid_z,
                "radius_m": max(20.0, count * spacing),
            }))
        oc_res = None
        if "clock_pct" in params and params["clock_pct"] is not None:
            oc_res = _safe_json(call_fn("/set_overclock", "POST", {
                "x": mid_x, "y": mid_y, "z": mid_z,
                "radius_m": max(20.0, count * spacing),
                "clock_pct": float(params["clock_pct"]),
                "add_shards": bool(params.get("add_shards", False)),
            }))
        steps.append({
            "step": "4_5_deploy_and_configure_factory",
            "ok": built_machines > 0,
            "machine": machine_query,
            "builtCount": built_machines,
            "requestedCount": count,
            "beltFromInputOk": bool(belt_fac_res.get("ok")),
            "recipeResult": rec_res,
            "overclockResult": oc_res,
        })

    # --- STEP 6: Wire Power sequentially (try Power Pole Mk.2, auto-fallback to Mk.1 for early game!) ---
    if wire_power:
        pole_res = mcp("build", {"query": "Power Pole Mk.2", "x": pole_x, "y": pole_y, "z": pole_z, "yaw": 0})
        if not pole_res.get("ok"):
            pole_res = mcp("build", {"query": "Power Pole Mk.1", "x": pole_x, "y": pole_y, "z": pole_z, "yaw": 0})
        wired = 0
        if mcp("wire", {"x1": pole_x, "y1": pole_y, "z1": pole_z, "x2": mx, "y2": my, "z2": mz}).get("ok"):
            wired += 1
        for (fx, fy, fz) in machine_coords:
            if mcp("wire", {"x1": pole_x, "y1": pole_y, "z1": pole_z, "x2": fx, "y2": fy, "z2": fz}).get("ok"):
                wired += 1
        steps.append({"step": "6_power_pole", "ok": bool(pole_res.get("ok")), "x": pole_x, "y": pole_y, "z": pole_z, "wiresConnected": wired})

    # --- STEP 7: Output Storage & Belt ---
    out_res = mcp("build", {"query": storage_query, "x": out_x, "y": out_y, "z": out_z, "yaw": 0, "flat_z": pad_z})
    mid_x, mid_y, mid_z = machine_coords[len(machine_coords) // 2]
    belt_out_res = mcp("build_belt", {
        "query": belt_query, "mode": "curve", "radius_m": 6,
        "from_x": mid_x, "from_y": mid_y, "from_z": port_z,
        "to_x": out_x, "to_y": out_y, "to_z": port_z,
    })
    steps.append({
        "step": "7_output_storage",
        "ok": bool(out_res.get("ok")),
        "storage": {"x": out_x, "y": out_y, "z": out_z},
        "beltOk": bool(belt_out_res.get("ok")),
    })

    if label:
        call_fn("/map_markers", "POST", {"action": "add", "name": label, "category": "Factory", "x": mid_x, "y": mid_y, "z": mid_z})

    all_ok = all(s.get("ok", True) for s in steps)
    return {
        "ok": all_ok,
        "workflow": "mine_to_factory",
        "summary": f"{miner_type} -> {storage_query} -> {blueprint or f'{count}x {machine_query}'} -> {storage_query}",
        "steps": steps,
    }


def wf_survey_resources(call_fn: Callable, params: dict, mcp_fn: Callable | None = None) -> dict:
    """Find nearest resource nodes and recommend a flat_z elevation for a South-flowing factory deck."""
    mcp = mcp_fn or default_mcp_call
    x = float(params.get("x", 0.0))
    y = float(params.get("y", 0.0))
    z = float(params.get("z", 0.0))
    radius_m = float(params.get("radius_m", 500.0))
    resource = str(params.get("resource", "Iron")).strip() or "Iron"
    limit = max(1, min(15, int(params.get("limit", 6))))

    res = mcp("get_resource_nodes", {
        "near_x": x, "near_y": y, "near_z": z,
        "radius_m": radius_m, "resource": resource,
    })
    nodes = res.get("nodes") or []
    ranked = []
    for n in nodes:
        nx, ny, nz = float(n.get("x", 0)), float(n.get("y", 0)), float(n.get("z", 0))
        dist = round(math.hypot(nx - x, ny - y), 1)
        ranked.append({
            "resource": n.get("resource", resource),
            "purity": n.get("purity"),
            "distance_m": dist,
            "x": round(nx, 1), "y": round(ny, 1), "z": round(nz, 1),
        })
    ranked.sort(key=lambda d: d["distance_m"])
    top = ranked[:limit]

    rec_flat_z = None
    if top:
        nx, ny, nz = top[0]["x"], top[0]["y"], top[0]["z"]
        sample_zs = [nz]
        for dy in (20.0, 50.0, 80.0):
            g = mcp("get_ground_z", {"x": nx, "y": ny + dy})
            if "groundZ_m" in g:
                sample_zs.append(float(g["groundZ_m"]))
        rec_flat_z = float(math.ceil(max(sample_zs)) + 2)

    return {
        "ok": True,
        "workflow": "survey_resources",
        "resource": resource,
        "totalFound": len(ranked),
        "nearest": top,
        "recommendedFlatZ": rec_flat_z,
        "hint": "Use build_logistics(action='build_extractor') on a node, and lay Foundations at recommendedFlatZ South (+Y) of it.",
    }


def wf_build_power_plant(call_fn: Callable, params: dict, mcp_fn: Callable | None = None) -> dict:
    """
    Crash-safe Biomass Power Plant builder:
      1) Lay flat 1m Foundations first
      2) Build `count` Biomass Burners along +Y (10m spacing) & fuel each with Solid Biofuel (inventory_index=1)
      3) Place Power Poles Mk.1 (1 per 2 burners) & wire all burners + chain poles into one grid
    """
    mcp = mcp_fn or default_mcp_call
    x = float(params.get("x", 0.0))
    y = float(params.get("y", 0.0))
    z = float(params.get("z", 0.0))
    count = max(1, min(12, int(params.get("count", 6))))
    fuel_count = max(0, min(200, int(params.get("fuel_count", 200))))

    if "flat_z" in params and params["flat_z"] is not None:
        flat_z = float(params["flat_z"])
    else:
        g = mcp("get_ground_z", {"x": x, "y": y})
        flat_z = float(math.ceil(float(g.get("groundZ_m", z))) + 2)
    deck_z = round(flat_z + 0.5, 2)

    # 1. Lay flat 1m foundations under burners (x) and power poles (x + 8)
    tiles = []
    span_y = count * 10 + 12
    for dy in range(-4, span_y, 8):
        for dx in (-8, 0, 8, 16):
            tiles.append({"query": "Foundation", "x": round(x + dx, 1), "y": round(y + dy, 1), "z": flat_z, "yaw": 0, "grid": 8, "flat_z": flat_z})
    built_f = 0
    for i in range(0, len(tiles), 40):
        r = mcp("build_many", {"items": tiles[i:i+40]})
        built_f += int(r.get("built", 0))

    # 2. Place & fuel Biomass Burners
    gens = []
    for i in range(count):
        gy = round(y + i * 10.0, 1)
        r = mcp("build", {"query": "Biomass Burner", "x": x, "y": gy, "z": deck_z, "yaw": 0})
        if r.get("ok"):
            az = float(r["at"]["z"])
            gens.append((x, gy, az))
            if fuel_count > 0:
                call_fn("/transfer_inventory", "POST", {
                    "x": x, "y": gy, "z": az, "radius_m": 3.0,
                    "action": "add", "item": "Desc_Biofuel_C", "count": fuel_count, "inventory_index": 1,
                })

    # 3. Place Power Poles Mk.1 (1 pole per 2 burners, offset +10m East to clear burner hitboxes)
    poles = []
    for p_idx in range(0, len(gens), 2):
        py = round(y + p_idx * 10.0 + 5.0, 1)
        px = round(x + 10.0, 1)
        r = mcp("build", {"query": "Power Pole Mk.1", "x": px, "y": py, "z": deck_z, "yaw": 0})
        if r.get("ok"):
            poles.append((px, py, float(r["at"]["z"])))

    wires_ok = 0
    wires_total = 0
    for idx, pole in enumerate(poles):
        for g_idx in (idx * 2, idx * 2 + 1):
            if g_idx < len(gens):
                wires_total += 1
                g = gens[g_idx]
                if mcp("wire", {"x1": pole[0], "y1": pole[1], "z1": pole[2], "x2": g[0], "y2": g[1], "z2": g[2]}).get("ok"):
                    wires_ok += 1
        if idx > 0:
            wires_total += 1
            prev = poles[idx - 1]
            if mcp("wire", {"x1": prev[0], "y1": prev[1], "z1": prev[2], "x2": pole[0], "y2": pole[1], "z2": pole[2]}).get("ok"):
                wires_ok += 1

    pwr = _safe_json(call_fn("/power_switches", "GET", None))
    return {
        "ok": len(gens) > 0,
        "workflow": "build_power_plant",
        "flatZ": flat_z,
        "deckZ": deck_z,
        "foundationsBuilt": built_f,
        "burnersBuilt": len(gens),
        "polesBuilt": len(poles),
        "wiresConnected": f"{wires_ok}/{wires_total}",
        "tieInPole": {"x": poles[-1][0], "y": poles[-1][1], "z": poles[-1][2]} if poles else None,
        "powerGrids": pwr.get("powerGrids") or [],
    }


WORKFLOWS: dict[str, Callable] = {
    "world_snapshot": wf_world_snapshot,
    "diagnose_area": wf_diagnose_area,
    "survey_resources": wf_survey_resources,
    "build_power_plant": wf_build_power_plant,
    "daylight_screenshot": wf_daylight_screenshot,
    "safe_backup": wf_safe_backup,
    "mine_to_factory": wf_mine_to_factory,
}


def run_workflow(name: str, call_fn: Callable, params: dict | None = None) -> str:
    fn = WORKFLOWS.get(name)
    if fn is None:
        return json.dumps({
            "ok": False,
            "error": f"Unknown workflow '{name}'",
            "availableWorkflows": list(WORKFLOWS.keys()),
        })
    return json.dumps(fn(call_fn, params or {}))
