# AI Console (`AIConsole`)

Companion SML C++ mod for Satisfactory 1.0/1.1 exposing **69 local HTTP/JSON routes** on `http://127.0.0.1:8897`, plus a **universal, zero-dependency LLM layer** (`mcp_server.py`, `llm_agent.py`, `SYSTEM_PROMPT.md`) designed to work reliably with **any** LLM — from frontier models (Claude, Gemini, GPT) to smaller local models (Ollama, LM Studio, vLLM, OpenRouter).

## Why It Works Well With Any LLM

- **One-shot Smart Workflows (`workflows.py`):** `smart_workflow` combines multi-step tasks into a single call — `world_snapshot` (full save executive summary), `diagnose_area` (idle/unpowered machines, mixed belts, and pipe/headlift issues), `mine_to_factory` (end-to-end **Miner → Input Storage → Factory/Blueprint + Recipe + Power → Output Storage**), `daylight_screenshot`, and `safe_backup`.
- **15 clean, typed domain tools** instead of dumping 69 raw tools or forcing freeform JSON (`smart_workflow`, `rail_network`, `factory_control`, `build_logistics`, `power_and_fluids`, `transport_and_portals`, `inventory_and_depot`, `progression_and_research`, `world_and_environment`, `customize_and_signs`, `ai_pioneer`, `player_and_camera`, `console_command`, `console_help`, `console_call`).
- **Automatic input repair:** parses stringified JSON params, normalizes common alias typos (`radius` → `radius_m`, `pos` → `x,y,z`, `clock` → `clock_pct`), auto-fills missing `(x, y, z)` from the player's current position, truncates oversized responses safely, and returns fuzzy `"didYouMean"` hints on typos.
- **Self-documenting API:** `GET http://127.0.0.1:8897/help` returns all 69 routes directly from the running game.
- **Universal System Prompt:** [SYSTEM_PROMPT.md](SYSTEM_PROMPT.md) packs coordinate rules, best practices, and few-shot examples in < 600 tokens.

## Quick Install (Pre-Built Windows Mod)

Download `AIConsole-Win64.zip` from the [GitHub Releases](https://github.com/drukqaddik/satisfactory-mcp/releases) page and extract the `AIConsole` folder into your game's `FactoryGame/Mods/` directory (requires SML).

## Option 1: MCP Client (Antigravity, Claude Desktop, Cursor, Cline, Open WebUI, etc.)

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

## Option 2: Direct Universal LLM Runner (Ollama, LM Studio, vLLM, OpenAI, OpenRouter)

`llm_agent.py` uses only the Python 3 standard library and speaks the standard OpenAI Chat Completions + Tool Calling API:

```bash
# Ollama (default: http://127.0.0.1:11434/v1)
python3 AIConsole/llm_agent.py --model qwen2.5:14b

# LM Studio
python3 AIConsole/llm_agent.py --base-url http://127.0.0.1:1234/v1 --model local-model

# OpenRouter / OpenAI
python3 AIConsole/llm_agent.py --base-url https://openrouter.ai/api/v1 --api-key "$OPENROUTER_API_KEY" --model anthropic/claude-3.5-sonnet

# One-shot command
python3 AIConsole/llm_agent.py --model qwen2.5:14b "Check rail status and spawn the AI pioneer to follow me"
```
