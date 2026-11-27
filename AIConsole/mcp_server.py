#!/usr/bin/env python3
"""
Zero-dependency Model Context Protocol (MCP) stdio server for Satisfactory's
AIConsole mod (http://127.0.0.1:8897).

Works with any MCP-compatible LLM client (AI, Claude Desktop, Cursor,
Cline, Open WebUI, etc.) using only the Python 3 standard library.
"""

import json
import os
import sys
import urllib.error
import urllib.request

BASE_URL = os.environ.get("AI_CONSOLE_URL", "http://127.0.0.1:8897").rstrip("/")

TOOLS = [
    {
        "name": "satisfactory_console_help",
        "description": (
            "Fetch the live self-documenting catalog of all 69 Satisfactory "
            "AIConsole HTTP endpoints (rail, trains, belts, pipes, fluids, "
            "power, blueprints, recipes, overclocking, Somersloops, portals, lights, "
            "progression, MAM/Hard Drives, AWESOME Sink, Dimensional Depot, collectibles, "
            "foliage, map markers, saves, screenshots, AI Pioneer companion, and smooth player movement)."
        ),
        "inputSchema": {"type": "object", "properties": {}},
    },
    {
        "name": "satisfactory_console_call",
        "description": (
            "Call any of the 69 AIConsole endpoints on http://127.0.0.1:8897. "
            "Call satisfactory_console_help first if you need exact path names or parameter schemas. "
            "All x, y, z, and radius_m coordinates are in meters."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "path": {
                    "type": "string",
                    "description": "Endpoint path starting with '/', e.g. '/rail_status', '/factory_audit', '/ai_pioneer'.",
                },
                "method": {
                    "type": "string",
                    "enum": ["GET", "POST"],
                    "description": "HTTP method (default: POST if body is provided, else GET).",
                },
                "body": {
                    "type": "object",
                    "description": "Optional JSON request body for POST endpoints.",
                },
            },
            "required": ["path"],
        },
    },
]


def http_call(path: str, method: str = "GET", body: dict | None = None) -> str:
    if not path.startswith("/"):
        path = "/" + path
    url = BASE_URL + path
    data = None
    headers = {}
    if body is not None:
        data = json.dumps(body).encode("utf-8")
        headers["Content-Type"] = "application/json"
        if method == "GET":
            method = "POST"
    req = urllib.request.Request(url, data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(req, timeout=30) as resp:
            return resp.read().decode("utf-8", errors="replace")
    except urllib.error.HTTPError as e:
        err_body = e.read().decode("utf-8", errors="replace")
        return json.dumps({"ok": False, "status": e.code, "error": err_body or str(e)})
    except Exception as e:
        return json.dumps({"ok": False, "error": f"Failed to reach {url}: {e} (is Satisfactory running with AIConsole loaded?)"})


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
                "serverInfo": {"name": "ai-satisfactory-console", "version": "1.0.0"},
            },
        })
    elif method == "notifications/initialized":
        return
    elif method == "ping":
        send_msg({"jsonrpc": "2.0", "id": req_id, "result": {}})
    elif method == "tools/list":
        send_msg({"jsonrpc": "2.0", "id": req_id, "result": {"tools": TOOLS}})
    elif method == "tools/call":
        name = params.get("name", "")
        args = params.get("arguments") or {}
        if name == "satisfactory_console_help":
            text = http_call("/help", "GET", None)
        elif name == "satisfactory_console_call":
            path = str(args.get("path", "/help"))
            body = args.get("body")
            http_method = args.get("method") or ("POST" if body is not None else "GET")
            text = http_call(path, http_method, body)
        else:
            send_msg({
                "jsonrpc": "2.0",
                "id": req_id,
                "error": {"code": -32601, "message": f"Unknown tool: {name}"},
            })
            return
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
