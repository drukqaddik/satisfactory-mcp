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
import urllib.error
import urllib.request
from typing import Callable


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
    """Call SatisfactoryMCP's native JSON-RPC endpoint (http://127.0.0.1:8898/mcp)."""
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
    try:
        with urllib.request.urlopen(req, timeout=30) as resp:
            data = json.loads(resp.read().decode("utf-8", errors="replace"))
        result = data.get("result") or {}
        content = result.get("content") or []
        if content and isinstance(content[0], dict) and "text" in content[0]:
            parsed = _safe_json(content[0]["text"])
            parsed.setdefault("ok", not result.get("isError", False))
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
    "smelter": ("Build_SmelterMk1_C", 8.0),
    "constructor": ("Build_ConstructorMk1_C", 10.0),
    "assembler": ("Build_AssemblerMk1_C", 12.0),
    "foundry": ("Build_FoundryMk1_C", 12.0),
    "refinery": ("Build_OilRefinery_C", 12.0),
    "manufacturer": ("Build_ManufacturerMk1_C", 20.0),
}

STORAGE_ALIASES = {
    "storage_mk1": "Build_StorageContainerMk1_C",
    "mk1": "Build_StorageContainerMk1_C",
    "storage_mk2": "Build_StorageContainerMk2_C",
    "mk2": "Build_StorageContainerMk2_C",
    "industrial": "Build_StorageContainerMk2_C",
}


def wf_mine_to_factory(call_fn: Callable, params: dict, mcp_fn: Callable | None = None) -> dict:
    """
    End-to-end starter production line workflow:
      1) Install a Miner on the resource node at (x, y, z)
      2) Setup Input Storage downstream & belt Miner -> Input Storage
      3) Deploy Factory (machines or saved .sbp blueprint) on foundations, set recipe/overclock,
         connect Input Storage -> Factory belts, and wire power pole to miner + machines
      4) Setup Output Storage downstream & belt Factory -> Output Storage (+ optional map marker)
    """
    mcp = mcp_fn or default_mcp_call

    x = float(params.get("x", 0.0))
    y = float(params.get("y", 0.0))
    z = float(params.get("z", 0.0))
    yaw = float(params.get("yaw", 0.0))
    rad = math.radians(yaw)
    fwd_x, fwd_y = math.cos(rad), math.sin(rad)
    right_x, right_y = -math.sin(rad), math.cos(rad)

    miner_type = str(params.get("miner_type", "miner_mk2"))
    storage_key = str(params.get("storage_type", "storage_mk1")).lower()
    storage_class = STORAGE_ALIASES.get(storage_key, params.get("storage_type", "Build_StorageContainerMk1_C"))
    machine_raw = str(params.get("machine", "smelter"))
    machine_class, default_spacing = MACHINE_ALIASES.get(machine_raw.lower(), (machine_raw, 10.0))
    blueprint = str(params.get("blueprint", "")).strip()
    count = max(1, min(8, int(params.get("count", 1))))
    spacing = float(params.get("spacing_m", default_spacing))
    recipe = str(params.get("recipe", "")).strip()
    belt_mk = max(1, min(6, int(params.get("belt_mk", 3))))
    belt_class = f"Build_ConveyorBeltMk{belt_mk}_C"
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

    # --- STEP 1: Install Miner ---
    if dry_run:
        mx, my, mz = x, y, z
        steps.append({"step": "1_install_miner", "dryRun": True, "type": miner_type, "x": mx, "y": my, "z": mz, "yaw": yaw})
    else:
        miner_res = _safe_json(call_fn("/build_extractor", "POST", {
            "type": miner_type, "x": x, "y": y, "z": z, "yaw": yaw,
            "search_radius_m": float(params.get("search_radius_m", 30.0)),
        }))
        mx = float(miner_res.get("x", x))
        my = float(miner_res.get("y", y))
        mz = float(miner_res.get("z", z))
        steps.append({"step": "1_install_miner", "ok": bool(miner_res.get("ok")), "actor": miner_res.get("actor"), "x": mx, "y": my, "z": mz, "error": miner_res.get("error")})

    # Compute aligned coordinates relative to the snapped miner position
    pad_z = mz
    in_x, in_y, in_z = pt(16.0, 0.0, 0.0, mx, my, pad_z)
    fac_fwd = 32.0
    out_x, out_y, out_z = pt(50.0, 0.0, 0.0, mx, my, pad_z)
    pole_x, pole_y, pole_z = pt(24.0, -8.0, 0.0, mx, my, pad_z)

    machine_coords = []
    half = (count - 1) / 2.0
    for i in range(count):
        lat = (i - half) * spacing
        machine_coords.append(pt(fac_fwd, lat, 0.0, mx, my, pad_z))

    if dry_run:
        return {
            "ok": True,
            "workflow": "mine_to_factory",
            "dryRun": True,
            "layout": {
                "miner": {"type": miner_type, "x": mx, "y": my, "z": mz, "yaw": yaw},
                "inputStorage": {"class": storage_class, "x": in_x, "y": in_y, "z": in_z, "yaw": yaw},
                "factory": (
                    {"blueprint": blueprint, "x": machine_coords[0][0], "y": machine_coords[0][1], "z": machine_coords[0][2], "yaw": yaw}
                    if blueprint else
                    {"class": machine_class, "count": count, "recipe": recipe, "positions": [{"x": p[0], "y": p[1], "z": p[2]} for p in machine_coords]}
                ),
                "outputStorage": {"class": storage_class, "x": out_x, "y": out_y, "z": out_z, "yaw": yaw},
                "powerPole": {"x": pole_x, "y": pole_y, "z": pole_z} if wire_power else None,
                "beltClass": belt_class,
            },
        }

    # Optional foundation pad under input storage, factory, and output storage
    if place_foundations:
        f_items = []
        width_tiles = max(3, int(math.ceil((count * spacing + 12.0) / 8.0)))
        half_w = width_tiles // 2
        for df in (16.0, 24.0, 32.0, 40.0, 48.0):
            for dw in range(-half_w, half_w + 1):
                fx, fy, fz = pt(df, dw * 8.0, -1.0, mx, my, pad_z)
                f_items.append({"buildable": "Build_Foundation_8x1_01_C", "x": fx, "y": fy, "z": fz, "yaw": yaw})
        f_res = mcp("build_many", {"items": f_items})
        steps.append({"step": "1b_foundations", "ok": bool(f_res.get("ok")), "tiles": len(f_items)})

    # --- STEP 2: Setup Input Storage & connect Miner -> Input Storage ---
    in_res = mcp("build", {"buildable": storage_class, "x": in_x, "y": in_y, "z": in_z, "yaw": yaw})
    belt_in_res = mcp("build_belt", {
        "belt_class": belt_class,
        "from_x": mx, "from_y": my, "from_z": mz,
        "to_x": in_x, "to_y": in_y, "to_z": in_z,
    })
    steps.append({
        "step": "2_input_storage",
        "ok": bool(in_res.get("ok")),
        "storage": {"x": in_x, "y": in_y, "z": in_z},
        "beltOk": bool(belt_in_res.get("ok")),
    })

    # --- STEP 3: Deploy Factory (Blueprint OR Machine Array) + Recipe/Overclock + Power ---
    if blueprint:
        bx, by, bz = pt(fac_fwd, 0.0, 0.0, mx, my, pad_z)
        bp_res = _safe_json(call_fn("/blueprint/place", "POST", {"name": blueprint, "x": bx, "y": by, "z": bz, "yaw": yaw}))
        steps.append({"step": "3_deploy_factory_blueprint", "ok": bool(bp_res.get("ok")), "blueprint": blueprint, "x": bx, "y": by, "z": bz, "result": bp_res})
    else:
        built_machines = 0
        for (fx, fy, fz) in machine_coords:
            m_res = mcp("build", {"buildable": machine_class, "x": fx, "y": fy, "z": fz, "yaw": yaw})
            if m_res.get("ok"):
                built_machines += 1
        # Connect Input Storage -> primary machine (or center manifold)
        mid_x, mid_y, mid_z = machine_coords[len(machine_coords) // 2]
        belt_fac_res = mcp("build_belt", {
            "belt_class": belt_class,
            "from_x": in_x, "from_y": in_y, "from_z": in_z,
            "to_x": mid_x, "to_y": mid_y, "to_z": mid_z,
        })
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
            "step": "3_deploy_factory",
            "ok": built_machines > 0,
            "machineClass": machine_class,
            "builtCount": built_machines,
            "requestedCount": count,
            "beltFromInputOk": bool(belt_fac_res.get("ok")),
            "recipeResult": rec_res,
            "overclockResult": oc_res,
        })

    if wire_power:
        pole_res = mcp("build", {"buildable": "Build_PowerPoleMk2_C", "x": pole_x, "y": pole_y, "z": pole_z, "yaw": yaw})
        wired = 0
        if mcp("wire", {"x1": pole_x, "y1": pole_y, "z1": pole_z, "x2": mx, "y2": my, "z2": mz}).get("ok"):
            wired += 1
        for (fx, fy, fz) in machine_coords:
            if mcp("wire", {"x1": pole_x, "y1": pole_y, "z1": pole_z, "x2": fx, "y2": fy, "z2": fz}).get("ok"):
                wired += 1
        steps.append({"step": "3b_power_pole", "ok": bool(pole_res.get("ok")), "x": pole_x, "y": pole_y, "z": pole_z, "wiresConnected": wired})

    # --- STEP 4: Setup Output Storage & connect Factory -> Output Storage ---
    out_res = mcp("build", {"buildable": storage_class, "x": out_x, "y": out_y, "z": out_z, "yaw": yaw})
    mid_x, mid_y, mid_z = machine_coords[len(machine_coords) // 2]
    belt_out_res = mcp("build_belt", {
        "belt_class": belt_class,
        "from_x": mid_x, "from_y": mid_y, "from_z": mid_z,
        "to_x": out_x, "to_y": out_y, "to_z": out_z,
    })
    steps.append({
        "step": "4_output_storage",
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
        "summary": f"{miner_type} -> {storage_class} -> {blueprint or f'{count}x {machine_class}'} -> {storage_class}",
        "steps": steps,
    }


WORKFLOWS: dict[str, Callable] = {
    "world_snapshot": wf_world_snapshot,
    "diagnose_area": wf_diagnose_area,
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
