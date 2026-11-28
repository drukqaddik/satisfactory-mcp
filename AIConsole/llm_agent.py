#!/usr/bin/env python3
"""
Universal, zero-dependency LLM agent runner for Satisfactory's AIConsole mod.

Speaks the standard OpenAI Chat Completions + Tool Calling API, so it works
out-of-the-box with ANY compatible backend:
  - Ollama:      --base-url http://127.0.0.1:11434/v1 --model qwen2.5:14b
  - LM Studio:   --base-url http://127.0.0.1:1234/v1  --model local-model
  - vLLM:        --base-url http://127.0.0.1:8000/v1  --model ...
  - OpenRouter:  --base-url https://openrouter.ai/api/v1 --api-key $OPENROUTER_API_KEY --model ...
  - OpenAI:      --base-url https://api.openai.com/v1    --api-key $OPENAI_API_KEY     --model gpt-4o-mini

Shares the exact same 14 typed tools and auto-repair middleware from mcp_server.py.
"""

import argparse
import json
import os
import sys
import urllib.error
import urllib.request

from mcp_server import COMPACT_MODE, COMPACT_TOOL_NAMES, TOOLS, dispatch_tool

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))


def load_system_prompt() -> str:
    prompt_path = os.path.join(SCRIPT_DIR, "SYSTEM_PROMPT.md")
    if os.path.isfile(prompt_path):
        with open(prompt_path, "r", encoding="utf-8") as f:
            text = f.read()
        parts = text.split("---", 1)
        return parts[1].strip() if len(parts) == 2 else text.strip()
    return "You are an expert Satisfactory factory engineer controlling the game via AIConsole tools. All coordinates are in meters."


def openai_tools(compact: bool = COMPACT_MODE) -> list[dict]:
    selected = [t for t in TOOLS if t["name"] in COMPACT_TOOL_NAMES] if compact else TOOLS
    return [
        {
            "type": "function",
            "function": {
                "name": t["name"],
                "description": t["description"],
                "parameters": t["inputSchema"],
            },
        }
        for t in selected
    ]


def chat_completion(base_url: str, api_key: str, model: str, messages: list[dict], tools: list[dict], no_think: bool = False) -> dict:
    url = base_url.rstrip("/") + "/chat/completions"
    payload = {
        "model": model,
        "messages": messages,
        "tools": tools,
        "tool_choice": "auto",
    }
    if no_think:
        payload["think"] = False
        payload["reasoning_effort"] = "none"
    headers = {"Content-Type": "application/json"}
    if api_key:
        headers["Authorization"] = f"Bearer {api_key}"
    req = urllib.request.Request(url, data=json.dumps(payload).encode("utf-8"), headers=headers, method="POST")
    try:
        with urllib.request.urlopen(req, timeout=180) as resp:
            return json.loads(resp.read().decode("utf-8", errors="replace"))
    except urllib.error.HTTPError as e:
        body = e.read().decode("utf-8", errors="replace")
        raise RuntimeError(f"LLM API HTTP {e.code}: {body}") from e


def run_turn(base_url: str, api_key: str, model: str, messages: list[dict], tools: list[dict], max_steps: int, no_think: bool = False) -> str:
    for _ in range(max_steps):
        resp = chat_completion(base_url, api_key, model, messages, tools, no_think=no_think)
        choice = (resp.get("choices") or [{}])[0]
        msg = choice.get("message") or {}
        messages.append(msg)

        tool_calls = msg.get("tool_calls") or []
        if not tool_calls:
            return msg.get("content") or ""

        for tc in tool_calls:
            fn = tc.get("function") or {}
            fn_name = fn.get("name", "")
            fn_args = fn.get("arguments", "{}")
            print(f"  [tool] {fn_name}({fn_args})", file=sys.stderr, flush=True)
            result_text = dispatch_tool(fn_name, fn_args)
            messages.append({
                "role": "tool",
                "tool_call_id": tc.get("id", fn_name),
                "name": fn_name,
                "content": result_text,
            })

    return "(Reached max tool steps without final reply.)"


def main() -> None:
    parser = argparse.ArgumentParser(description="Universal OpenAI-compatible Satisfactory AI Console agent")
    parser.add_argument("--base-url", default=os.environ.get("LLM_BASE_URL", "http://127.0.0.1:11434/v1"),
                        help="OpenAI-compatible API base URL (default: Ollama http://127.0.0.1:11434/v1)")
    parser.add_argument("--model", default=os.environ.get("LLM_MODEL", "qwen2.5:14b"),
                        help="Model name (e.g. qwen2.5:14b, llama3.1:8b, gpt-4o-mini)")
    parser.add_argument("--api-key", default=os.environ.get("LLM_API_KEY", "ollama"),
                        help="API key (not required for local Ollama/LM Studio)")
    parser.add_argument("--max-steps", type=int, default=12, help="Max tool-call rounds per user turn")
    parser.add_argument("--compact", action="store_true", default=COMPACT_MODE, help="Expose only the 6 core factory-building tools (best for 4B-14B local models)")
    parser.add_argument("--no-think", action="store_true", help="Disable reasoning/thinking tokens (prevents Qwen3 thinking loops on small local models)")
    parser.add_argument("prompt", nargs="*", help="Optional one-shot prompt; omit for interactive chat")
    args = parser.parse_args()

    tools = openai_tools(compact=args.compact)
    messages = [{"role": "system", "content": load_system_prompt()}]

    if args.prompt:
        messages.append({"role": "user", "content": " ".join(args.prompt)})
        print(run_turn(args.base_url, args.api_key, args.model, messages, tools, args.max_steps, no_think=args.no_think))
        return

    print(f"Satisfactory AI Console Agent ({args.model} @ {args.base_url}) — type 'exit' to quit.")
    while True:
        try:
            user_input = input("\nYou> ").strip()
        except (EOFError, KeyboardInterrupt):
            print()
            break
        if not user_input or user_input.lower() in ("exit", "quit"):
            break
        messages.append({"role": "user", "content": user_input})
        try:
            reply = run_turn(args.base_url, args.api_key, args.model, messages, tools, args.max_steps, no_think=args.no_think)
            print(f"\nAI> {reply}")
        except Exception as e:
            print(f"\n[error] {e}", file=sys.stderr)


if __name__ == "__main__":
    main()
