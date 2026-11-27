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
from typing import Callable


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


WORKFLOWS: dict[str, Callable] = {
    "world_snapshot": wf_world_snapshot,
    "diagnose_area": wf_diagnose_area,
    "daylight_screenshot": wf_daylight_screenshot,
    "safe_backup": wf_safe_backup,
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
