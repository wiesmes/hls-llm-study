# llm_client.py
# Sends a prompt to the local Ollama server and returns the model's reply.

import json
from pathlib import Path

import requests

OLLAMA_URL = "http://localhost:11434/api/generate"
OLLAMA_MODEL = "qwen2.5-coder:7b"
NUM_PREDICT = 2048
REQUEST_TIMEOUT_SECONDS = 1800


class ModelCallError(Exception):
    def __init__(self, status, detail):
        super().__init__(detail)
        self.status = status


def connection_refused(error):
    pending = [error]
    seen = set()
    while pending:
        cause = pending.pop()
        if id(cause) in seen:
            continue
        seen.add(id(cause))
        if isinstance(cause, ConnectionRefusedError):
            return True
        pending.extend(item for item in (
            cause.__cause__, cause.__context__, getattr(cause, "reason", None),
            *cause.args,
        ) if isinstance(item, BaseException))
    return False


def ask(prompt, *, num_ctx=4096, seed=None, request_log=None):
    options = {"temperature": 0.8, "num_ctx": num_ctx, "num_predict": NUM_PREDICT}
    if seed is not None:
        options["seed"] = seed
    payload = {"model": OLLAMA_MODEL, "prompt": prompt, "stream": False, "options": options}
    if request_log is not None:
        metadata = {"model": OLLAMA_MODEL, "options": options,
                    "timeout_seconds": REQUEST_TIMEOUT_SECONDS}
        Path(request_log).write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")

    try:
        response = requests.post(OLLAMA_URL, json=payload, timeout=REQUEST_TIMEOUT_SECONDS)
        response.raise_for_status()
        data = response.json()
        reply = data.get("response") if isinstance(data, dict) else None
        if not isinstance(reply, str) or data.get("error"):
            raise ModelCallError("llm_error", str(data.get("error") or "Invalid Ollama response")
                                 if isinstance(data, dict) else "Invalid Ollama response")
    except requests.Timeout as error:
        raise ModelCallError("llm_timeout", str(error)) from error
    except requests.RequestException as error:
        status = "tool_error" if connection_refused(error) else "llm_error"
        raise ModelCallError(status, str(error)) from error

    ask.last_counts = {key: data.get(key) for key in ("prompt_eval_count", "eval_count")}
    return reply


def save_counts(path):
    """Save token counts for the most recent successful ask(), without changing its return type."""
    Path(path).write_text(json.dumps(ask.last_counts, indent=2) + "\n", encoding="utf-8")
