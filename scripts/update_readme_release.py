#!/usr/bin/env python3
"""Automate Termprism release notes, CHANGELOG.md, and README.md using Git diff + GitHub Models (or Gemini fallback)."""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

_EXCLUDED_GEMINI_TOKENS = (
    "-image",
    "-tts",
    "-live",
    "-embedding",
    "-transcribe",
    "computer-use",
    "robotics",
    "customtools",
    "deep-research",
    "gemini-1.",
    "gemini-2.0",
)

_DIFF_EXCLUDES = [
    ":(exclude)version.txt",
    ":(exclude)CHANGELOG.md",
    ":(exclude)README.md",
    ":(exclude)assets/**",
    ":(exclude)*.png",
    ":(exclude)*.gif",
    ":(exclude)*.jpg",
    ":(exclude)*.zip",
    ":(exclude)*.wasm",
]

_DIFF_EXCLUDES_FALLBACK = [
    ":(exclude)version.txt",
    ":(exclude)assets/**",
    ":(exclude)*.png",
    ":(exclude)*.gif",
    ":(exclude)*.zip",
]


def _http_err_detail(exc: Exception) -> str:
    if isinstance(exc, urllib.error.HTTPError):
        body = ""
        try:
            body = exc.read(300).decode("utf-8", errors="ignore").replace("\n", " ").strip()
        except Exception:
            pass
        return f"HTTP {exc.code}" + (f": {body[:160]}" if body else "")
    return type(exc).__name__


def _run_git(repo_dir: Path, args: list[str]) -> tuple[int, str]:
    try:
        proc = subprocess.run(
            ["git", "-C", str(repo_dir), *args],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=20,
        )
        return proc.returncode, proc.stdout
    except Exception:
        return 1, ""


def _semver_key(tag_name: str) -> tuple[int, int, int] | None:
    m = re.match(r"^v?(\d+)\.(\d+)\.(\d+)(?:-STABLE)?$", tag_name.strip())
    if not m:
        return None
    return (int(m.group(1)), int(m.group(2)), int(m.group(3)))


def _find_previous_stable_tag(repo_dir: Path, current_base: str) -> str:
    rc, out = _run_git(repo_dir, ["tag", "-l", "v[0-9]*.[0-9]*.[0-9]*"])
    if rc != 0 or not out.strip():
        return ""
    cur_key = _semver_key(current_base)
    candidates: list[tuple[tuple[int, int, int], str]] = []
    for raw in out.splitlines():
        tag = raw.strip()
        key = _semver_key(tag)
        if not key:
            continue
        if cur_key and key >= cur_key:
            continue
        candidates.append((key, tag))
    if not candidates:
        # If no strictly older tag, pick highest official tag
        for raw in out.splitlines():
            tag = raw.strip()
            key = _semver_key(tag)
            if key:
                candidates.append((key, tag))
    if not candidates:
        return ""
    candidates.sort(key=lambda item: item[0], reverse=True)
    return candidates[0][1]


def _resolve_git_ref(repo_dir: Path, raw_ref: str, current_tag: str, current_base: str) -> str:
    ref = raw_ref.strip()
    if not ref:
        return "HEAD"
    low = ref.lower()
    if low in {"new", "head", "atual", "latest", current_tag.lower(), current_base.lower(), f"{current_base.lower()}-stable"}:
        return "HEAD"

    clean = ref.lstrip("v")
    clean_no_stable = re.sub(r"-STABLE$", "", clean, flags=re.IGNORECASE)
    trials = [
        ref,
        f"v{clean}",
        f"v{clean_no_stable}",
        f"v{clean_no_stable}-STABLE",
        f"{clean_no_stable}-STABLE",
        clean_no_stable,
    ]
    for candidate in dict.fromkeys(trials):
        rc, _ = _run_git(repo_dir, ["rev-parse", "-q", "--verify", f"{candidate}^{{commit}}"])
        if rc == 0:
            return candidate
    return ""


def _beta_semver_key(tag_name: str) -> tuple[int, int, int, int, int] | None:
    m = re.match(r"^v?(\d+)\.(\d+)\.(\d+)(?:-beta\.(\d+))?(?:-STABLE)?$", tag_name.strip())
    if not m:
        return None
    beta_num = int(m.group(4)) if m.group(4) is not None else -1
    is_stable = 1 if beta_num == -1 else 0
    return (int(m.group(1)), int(m.group(2)), int(m.group(3)), is_stable, beta_num)


def _find_previous_any_tag(repo_dir: Path, current_tag: str) -> str:
    rc, out = _run_git(repo_dir, ["tag", "-l", "v[0-9]*.[0-9]*.[0-9]*"])
    if rc != 0 or not out.strip():
        return ""
    cur_norm = current_tag.strip()
    candidates: list[tuple[tuple[int, int, int, int, int], str]] = []
    for raw in out.splitlines():
        tag = raw.strip()
        if not tag or tag == cur_norm:
            continue
        key = _beta_semver_key(tag)
        if key:
            candidates.append((key, tag))
    if not candidates:
        return ""
    candidates.sort(key=lambda item: item[0], reverse=True)
    return candidates[0][1]


def _has_meaningful_diff(repo_dir: Path, base_ref: str, head_ref: str) -> bool:
    rc, out = _run_git(
        repo_dir,
        ["diff", "--name-only", base_ref, head_ref, "--", ".", ":(exclude)version.txt", ":(exclude)CHANGELOG.md"],
    )
    return rc == 0 and bool(out.strip())


def resolve_diff_endpoints(
    repo_dir: Path,
    diff_range: str,
    current_tag: str,
    current_base: str,
    mode: str = "release",
    has_existing_section: bool = False,
) -> tuple[str, str, str]:
    """Return (git_base_ref, git_head_ref, human_label)."""
    if diff_range and ".." in diff_range:
        left, right = diff_range.split("..", 1)
        base_ref = _resolve_git_ref(repo_dir, left, current_tag, current_base)
        head_ref = _resolve_git_ref(repo_dir, right, current_tag, current_base) or "HEAD"
        if base_ref:
            head_label = current_tag if head_ref == "HEAD" else head_ref
            return base_ref, head_ref, f"{base_ref}..{head_label}"
        print(f"[diff] Aviso: referência base '{left}' não encontrada no Git; usando última tag.", file=sys.stderr)

    if mode == "beta":
        prev_any = _find_previous_any_tag(repo_dir, current_tag)
        if prev_any:
            return prev_any, "HEAD", f"{prev_any}..{current_tag}"
        return "", "HEAD", current_tag

    if mode == "update-current" and has_existing_section:
        cur_ref = _resolve_git_ref(repo_dir, current_tag, current_tag, current_base)
        if cur_ref and cur_ref != "HEAD" and _has_meaningful_diff(repo_dir, cur_ref, "HEAD"):
            return cur_ref, "HEAD", f"{cur_ref}..HEAD"

    prev_tag = _find_previous_stable_tag(repo_dir, current_base)
    if prev_tag:
        return prev_tag, "HEAD", f"{prev_tag}..{current_tag}"
    return "", "HEAD", current_tag


def _filter_bot_commits(log_text: str) -> str:
    kept: list[str] = []
    for line in log_text.splitlines():
        low = line.strip().lower()
        if low.startswith(("- chore(release):", "- chore(bot):")):
            continue
        kept.append(line)
    return "\n".join(kept).strip()


def collect_repo_diff_context(
    repo_dir: Path,
    base_ref: str,
    head_ref: str,
    human_label: str,
    max_diff_chars: int = 18000,
    include_readme: bool = False,
) -> str:
    in_git_rc, _ = _run_git(repo_dir, ["rev-parse", "--is-inside-work-tree"])
    if in_git_rc != 0:
        return ""

    excludes = [e for e in _DIFF_EXCLUDES if not (include_readme and e == ":(exclude)README.md")]
    rev_spec = f"{base_ref}..{head_ref}" if base_ref else head_ref
    parts: list[str] = [f"Intervalo de comparação: {human_label}"]

    if base_ref:
        _, log_out = _run_git(repo_dir, ["log", rev_spec, "--pretty=format:- %s (%h)", "--no-merges"])
    else:
        _, log_out = _run_git(repo_dir, ["log", "-n", "25", head_ref, "--pretty=format:- %s (%h)", "--no-merges"])
    filtered_log = _filter_bot_commits(log_out)
    if filtered_log:
        parts.append("## Commits no intervalo\n" + filtered_log)

    if base_ref:
        _, stat_out = _run_git(repo_dir, ["diff", "--stat", base_ref, head_ref, "--", ".", *excludes])
        if stat_out.strip():
            parts.append("## Arquivos modificados (--stat)\n" + stat_out.strip())

        rc_d, diff_out = _run_git(repo_dir, ["diff", "--no-color", "-U2", base_ref, head_ref, "--", ".", *excludes])
        if rc_d != 0 or not diff_out.strip():
            _, diff_out = _run_git(repo_dir, ["diff", "--no-color", "-U2", base_ref, head_ref, "--", ".", *_DIFF_EXCLUDES_FALLBACK])
    else:
        _, stat_out = _run_git(repo_dir, ["show", "--stat", "--oneline", "-n", "10", head_ref])
        if stat_out.strip():
            parts.append("## Resumo de arquivos recentes\n" + stat_out.strip())
        _, diff_out = _run_git(repo_dir, ["diff", "--no-color", "-U2", f"{head_ref}~5", head_ref, "--", ".", *excludes])

    if diff_out.strip():
        snippet = diff_out.strip()
        if len(snippet) > max_diff_chars:
            snippet = snippet[:max_diff_chars] + "\n... [diff truncado por limite de tamanho] ..."
        parts.append("## Diff real do código e scripts\n```diff\n" + snippet + "\n```")

    return "\n\n".join(parts).strip()


def extract_changelog_section(changelog_text: str, version: str, tag: str) -> str:
    base = tag.lstrip("v")
    targets = {f"[{version}]", f"[{base}]", f"[{tag}]"}
    lines = changelog_text.splitlines()
    captured: list[str] = []
    capturing = False
    for line in lines:
        if re.match(r"^#\s+\[", line):
            if capturing:
                break
            if any(t in line for t in targets):
                capturing = True
                continue
        if capturing:
            captured.append(line)
    return "\n".join(captured).strip()


def clean_bullet_line(raw: str) -> str | None:
    s = raw.strip()
    if not s.startswith("- "):
        return None
    s = re.sub(r"^-\s+", "- ", s)
    s = s.strip("`").strip()
    if len(s) < 6:
        return None
    return s


def validate_readme_bullets(text: str) -> list[str] | None:
    if not text:
        return None
    bullets: list[str] = []
    for line in text.splitlines():
        s = line.strip()
        if not s or s.startswith("```"):
            continue
        if s.startswith("* "):
            s = "- " + s[2:].strip()
        if s.startswith("- "):
            cleaned = clean_bullet_line(s)
            if cleaned:
                bullets.append(cleaned)
    if 1 <= len(bullets) <= 7:
        return bullets[:6]
    return None


def validate_changelog_markdown(text: str) -> str | None:
    if not text:
        return None
    cleaned_lines: list[str] = []
    in_fence = False
    has_bullet = False

    for raw in text.splitlines():
        s = raw.rstrip()
        stripped = s.strip()
        if stripped.startswith("```"):
            in_fence = not in_fence
            continue
        # Remove top-level '# [version]' if the LLM emitted it redundantly
        if re.match(r"^#\s+\[", stripped):
            continue
        if stripped.startswith("* "):
            s = "- " + stripped[2:].strip()
            stripped = s.strip()
        if stripped.startswith("- "):
            has_bullet = True
        cleaned_lines.append(s)

    if not has_bullet:
        return None

    result = "\n".join(cleaned_lines).strip()
    # Ensure subsections like ### Adicionado exist; if missing, wrap nicely
    if "### " not in result:
        result = "### Alterações\n" + result
    return result


def build_changelog_prompt(version: str, diff_label: str, source_text: str, is_beta: bool = False) -> str:
    kind = "versão beta (pré-lançamento)" if is_beta else "versão oficial"
    return (
        f"Você é o engenheiro de release responsável pelo CHANGELOG oficial do projeto Termprism (engine de shaders de terminal em C).\n"
        f"Analise o histórico de commits, estatísticas de arquivos e o **diff real de código** referente ao intervalo `{diff_label}` "
        f"para gerar a seção da {kind} **{version}** no `CHANGELOG.md`.\n\n"
        f"Regras obrigatórias:\n"
        f"- Escreva em Português (pt-BR) técnico, claro e preciso, detalhando o que realmente mudou no código, documentação, CLI, build ou workflows.\n"
        f"- Organize APENAS nas subseções aplicáveis dentre: `### Adicionado`, `### Otimizado`, `### Corrigido`, `### Alterado`, `### Removido`.\n"
        f"- Cada item deve usar o formato: `- **Componente / Recurso:** explicação detalhada e precisa baseada no diff.`\n"
        f"- NÃO invente alterações que não estejam nos commits ou no diff.\n"
        f"- NÃO inclua o título principal `# [{version}]`, introduções, despedidas ou blocos ```markdown```.\n\n"
        f"Contexto do repositório (`{diff_label}`):\n{source_text[:22000]}"
    )


def build_update_current_changelog_prompt(
    version: str,
    diff_label: str,
    existing_section: str,
    diff_context: str,
) -> str:
    return (
        f"Você é o bot de documentação do projeto Termprism (engine de shaders de terminal em C).\n"
        f"Você NÃO está criando uma nova versão. Sua tarefa é **atualizar e enriquecer** a seção existente "
        f"da versão atual **{version}** no `CHANGELOG.md`, mantendo os itens válidos já documentados e "
        f"incorporando as mudanças recentes (documentação, CI/CD, scripts ou código) abaixo.\n\n"
        f"Regras obrigatórias:\n"
        f"- Escreva em Português (pt-BR) técnico, claro e preciso.\n"
        f"- Organize APENAS nas subseções aplicáveis dentre: `### Adicionado`, `### Otimizado`, `### Corrigido`, `### Alterado`, `### Removido`.\n"
        f"- Cada item deve usar o formato: `- **Componente / Recurso:** explicação detalhada e precisa.`\n"
        f"- Preserve as informações válidas da seção atual e integre/atualize o que mudou no diff sem duplicar tópicos.\n"
        f"- NÃO invente alterações que não estejam nos textos ou no diff.\n"
        f"- NÃO inclua o título principal `# [{version}]`, introduções, despedidas ou blocos ```markdown```.\n\n"
        f"=== Seção atual da {version} no CHANGELOG.md ===\n{existing_section[:9000]}\n\n"
        f"=== Novas alterações no repositório ({diff_label}) ===\n{diff_context[:14000]}"
    )


def build_readme_prompt(version: str, diff_label: str, source_text: str) -> str:
    return (
        f"Você é o bot de release do projeto Termprism (engine de shaders de terminal em C).\n"
        f"Com base nas mudanças consolidadas da versão **{version}** (`{diff_label}`), "
        f"gere de 1 a 6 tópicos resumidos (preferencialmente 4 a 6 se houver várias mudanças) "
        f"em Português (pt-BR) para a seção 'Novidades da versão' do `README.md`.\n\n"
        f"Regras obrigatórias:\n"
        f"- Use SOMENTE linhas no formato exato: `- **Título curto** — resumo direto em até 1 linha`\n"
        f"- Traduza commits crus em descrições claras, elegantes e profissionais.\n"
        f"- Agrupe melhorias técnicas correlatas em tópicos unificados.\n"
        f"- NÃO invente recursos que não estejam no texto-fonte.\n"
        f"- NÃO escreva título, introdução, conclusão ou blocos ```.\n\n"
        f"Mudanças da versão:\n{source_text[:14000]}"
    )


def _github_models_generate(prompt: str, token: str, max_tokens: int = 1200) -> str | None:
    url = "https://models.github.ai/inference/chat/completions"
    env_model = os.environ.get("GITHUB_MODEL", "").strip()
    models_to_try = ([env_model] if env_model else []) + [
        "openai/gpt-4.1",
        "openai/gpt-4o-mini",
        "openai/gpt-4o",
    ]

    for model in dict.fromkeys(models_to_try):
        payload = {
            "model": model,
            "messages": [
                {
                    "role": "system",
                    "content": "Você é um assistente técnico de engenharia de software especialista em changelogs e release notes em pt-BR.",
                },
                {"role": "user", "content": prompt},
            ],
            "temperature": 0.2,
            "max_tokens": max_tokens,
        }
        req = urllib.request.Request(
            url,
            data=json.dumps(payload).encode("utf-8"),
            headers={
                "Content-Type": "application/json",
                "Accept": "application/json",
                "User-Agent": "Termprism-Release-Bot/1.0",
                "Authorization": f"Bearer {token}",
            },
            method="POST",
        )
        try:
            with urllib.request.urlopen(req, timeout=30) as resp:
                status = getattr(resp, "status", 200)
                ctype = resp.headers.get("Content-Type", "")
                raw = resp.read().decode("utf-8", errors="ignore")
            try:
                data = json.loads(raw)
            except ValueError:
                snippet = raw.replace("\n", " ").strip()[:160]
                print(
                    f"[github-models] Resposta não-JSON para {model} (HTTP {status}, {ctype}): {snippet}",
                    file=sys.stderr,
                )
                continue
            text = data.get("choices", [{}])[0].get("message", {}).get("content", "")
            if text and text.strip():
                print(f"[github-models] Modelo usado: {model}")
                return text.strip()
        except urllib.error.HTTPError as exc:
            detail = _http_err_detail(exc)
            print(f"[github-models] Falha em {model}: {detail}", file=sys.stderr)
            if exc.code in (401, 403):
                return None
        except (urllib.error.URLError, TimeoutError, ValueError, KeyError, IndexError) as exc:
            print(f"[github-models] Erro de conexão em {model}: {_http_err_detail(exc)}", file=sys.stderr)
    return None


def _rank_gemini_model(model_id: str) -> tuple[int, int, int, int]:
    m = model_id.lower()
    m_ver = re.search(r"gemini-(\d+)(?:\.(\d+))?", m)
    maj = int(m_ver.group(1)) if m_ver else 0
    min_v = int(m_ver.group(2)) if (m_ver and m_ver.group(2)) else 0

    if "hydrogen" in m or ("flash" in m and "lite" not in m):
        tier = 4
    elif "flash-lite" in m or "lite" in m:
        tier = 3
    elif "pro" in m or "neon" in m:
        tier = 2
    else:
        tier = 1

    stable_bonus = 0 if ("preview" in m or "exp" in m) else 1
    return (maj, min_v, tier, stable_bonus)


def _discover_gemini_models(api_key: str) -> list[str]:
    url = "https://generativelanguage.googleapis.com/v1beta/models?pageSize=100"
    req = urllib.request.Request(url, headers={"x-goog-api-key": api_key}, method="GET")
    try:
        with urllib.request.urlopen(req, timeout=15) as resp:
            data = json.loads(resp.read().decode("utf-8"))
        candidates: list[str] = []
        for item in data.get("models", []):
            name = item.get("name", "")
            methods = item.get("supportedGenerationMethods", [])
            if not name.startswith("models/gemini-") or "generateContent" not in methods:
                continue
            model_id = name.split("/", 1)[1]
            lower = model_id.lower()
            if any(tok in lower for tok in _EXCLUDED_GEMINI_TOKENS):
                continue
            candidates.append(model_id)
        candidates.sort(key=_rank_gemini_model, reverse=True)
        return candidates
    except Exception as exc:
        print(f"[gemini-api] Falha ao listar modelos ({_http_err_detail(exc)}).", file=sys.stderr)
        return []


def _call_gemini_raw(model_id: str, prompt: str, api_key: str, with_thinking_zero: bool, max_tokens: int) -> tuple[str | None, int | None, str]:
    url = f"https://generativelanguage.googleapis.com/v1beta/models/{model_id}:generateContent"
    gen_cfg: dict[str, object] = {"temperature": 0.2, "maxOutputTokens": max_tokens}
    if with_thinking_zero:
        gen_cfg["thinkingConfig"] = {"thinkingBudget": 0}
    payload = {"contents": [{"parts": [{"text": prompt}]}], "generationConfig": gen_cfg}
    req = urllib.request.Request(
        url,
        data=json.dumps(payload).encode("utf-8"),
        headers={"Content-Type": "application/json", "x-goog-api-key": api_key},
        method="POST",
    )
    try:
        with urllib.request.urlopen(req, timeout=25) as resp:
            data = json.loads(resp.read().decode("utf-8"))
        parts = data.get("candidates", [{}])[0].get("content", {}).get("parts", [])
        text = "\n".join(p.get("text", "") for p in parts if isinstance(p, dict)).strip()
        return (text or None), 200, ""
    except urllib.error.HTTPError as exc:
        return None, exc.code, _http_err_detail(exc)
    except (urllib.error.URLError, TimeoutError, ValueError, KeyError, IndexError) as exc:
        return None, None, _http_err_detail(exc)


def _try_gemini_model(model_id: str, prompt: str, api_key: str, max_tokens: int) -> tuple[str | None, int | None, str]:
    text, status, err = _call_gemini_raw(model_id, prompt, api_key, with_thinking_zero=True, max_tokens=max_tokens)
    if status == 400 and "thinking" in err.lower():
        return _call_gemini_raw(model_id, prompt, api_key, with_thinking_zero=False, max_tokens=max_tokens)
    return text, status, err


def _append_discovered_models(queue: list[str], tried: set[str], api_key: str) -> None:
    for dm in _discover_gemini_models(api_key)[:5]:
        if dm not in tried and dm not in queue:
            queue.append(dm)


def _gemini_generate(prompt: str, api_key: str, max_tokens: int = 1200) -> str | None:
    env_model = os.environ.get("GEMINI_MODEL", "").strip()
    seed_models = ([env_model] if env_model else []) + [
        "gemini-4-hydrogen",
        "gemini-3-flash-preview",
        "gemini-3.5-flash-lite",
        "gemini-2.5-flash-lite",
    ]
    tried: set[str] = set()
    discovered_done = False
    queue = list(dict.fromkeys(seed_models))

    while queue:
        model_id = queue.pop(0)
        if not model_id or model_id in tried:
            continue
        tried.add(model_id)

        text, status, err = _try_gemini_model(model_id, prompt, api_key, max_tokens)
        if text:
            print(f"[gemini-api] Modelo usado: {model_id}")
            return text
        if status in (401, 403):
            print(f"[gemini-api] Chave sem permissão ({err}).", file=sys.stderr)
            return None
        if status == 404 and not discovered_done:
            discovered_done = True
            _append_discovered_models(queue, tried, api_key)
        elif err:
            print(f"[gemini-api] Falha em {model_id}: {err}", file=sys.stderr)

    return None


def _run_ai_with_priority(
    prompt: str,
    gh_token: str,
    gemini_key: str,
    validator,
    max_tokens: int = 1200,
):
    if gh_token:
        raw = _github_models_generate(prompt, gh_token, max_tokens=max_tokens)
        if raw:
            parsed = validator(raw)
            if parsed:
                return parsed, "github-models"

    if gemini_key:
        raw = _gemini_generate(prompt, gemini_key, max_tokens=max_tokens)
        if raw:
            parsed = validator(raw)
            if parsed:
                return parsed, "gemini-api"

    return None, "fallback-local"


def trim_sentence(text: str, max_len: int = 135) -> str:
    text = re.sub(r"\s+", " ", text).strip()
    if len(text) <= max_len:
        return text
    for sep in (". ", "; "):
        idx = text.rfind(sep, 40, max_len)
        if idx != -1:
            return text[:idx].rstrip(".,;: ")
    cut = text[:max_len].rsplit(" ", 1)[0].rstrip(".,;:—–- ")
    if cut.count("`") % 2 == 1:
        cut = cut[: cut.rfind("`")].rstrip(".,;:—–-( ")
    if cut.count("(") > cut.count(")"):
        cut = cut[: cut.rfind("(")].rstrip(".,;:—–- ")
    return f"{cut}…"


def _parse_commit_fallback_item(msg: str) -> tuple[str, str]:
    if ":" in msg and len(msg.split(":", 1)[0]) <= 24:
        prefix, rest = msg.split(":", 1)
        return prefix.strip(), trim_sentence(rest.strip())
    return trim_sentence(msg, 64), ""


def _collect_fallback_sections(source_text: str) -> dict[str, list[tuple[str, str]]]:
    sections: dict[str, list[tuple[str, str]]] = {}
    current_sec = "Geral"
    for raw in source_text.splitlines():
        s = raw.strip()
        if s.startswith("```"):
            break
        sec_m = re.match(r"^###\s+(.+)$", s)
        if sec_m:
            current_sec = sec_m.group(1).strip()
            continue
        m = re.match(r"^-\s+\*\*(.+?)\*\*\s*(?:[:—–-]\s*)?(.*)$", s)
        if m:
            title = m.group(1).rstrip(":").strip()
            desc = trim_sentence(m.group(2).strip()) if m.group(2).strip() else ""
            sections.setdefault(current_sec, []).append((title, desc))
            continue
        cm = re.match(r"^-\s+(.+?)(?:\s+\([0-9a-f]{7,}\))?$", s)
        if cm and not s.startswith("- **") and current_sec != "Arquivos modificados (--stat)":
            msg = cm.group(1).strip()
            if not msg.lower().startswith("chore(release):"):
                sections.setdefault(current_sec, []).append(_parse_commit_fallback_item(msg))
    return sections


def _pick_round_robin(sections: dict[str, list[tuple[str, str]]], limit: int = 5) -> list[tuple[str, str]]:
    picked: list[tuple[str, str]] = []
    sec_lists = [items[:] for items in sections.values() if items]
    while len(picked) < limit and any(sec_lists):
        for lst in sec_lists:
            if lst and len(picked) < limit:
                picked.append(lst.pop(0))
    return picked


def summarize_fallback(version: str, source_text: str) -> list[str]:
    sections = _collect_fallback_sections(source_text)
    picked = _pick_round_robin(sections, limit=5)
    if not picked:
        return [f"- **Versão {version}** — atualizações de estabilidade, desempenho e correções gerais"]
    return [f"- **{title}** — {desc}" if desc else f"- **{title}**" for title, desc in picked]


def build_changelog_fallback(version: str, source_text: str) -> str:
    buckets: dict[str, list[str]] = {
        "Adicionado": [],
        "Otimizado": [],
        "Corrigido": [],
        "Alterado": [],
    }
    in_commits = False
    for raw in source_text.splitlines():
        s = raw.strip()
        if s.startswith("## "):
            in_commits = "commits" in s.lower()
            continue
        if s.startswith("```"):
            break
        if not s.startswith("- "):
            continue
        msg = re.sub(r"\s+\([0-9a-f]{7,}\)$", "", s[2:].strip())
        if msg.lower().startswith("chore(release):"):
            continue
        low = msg.lower()
        if low.startswith(("feat", "add", "new")):
            buckets["Adicionado"].append(f"- **Recurso:** {msg}")
        elif low.startswith(("perf", "opt", "speed")):
            buckets["Otimizado"].append(f"- **Desempenho:** {msg}")
        elif low.startswith(("fix", "bug", "hotfix")):
            buckets["Corrigido"].append(f"- **Correção:** {msg}")
        elif in_commits or ":" in msg:
            buckets["Alterado"].append(f"- **Atualização:** {msg}")

    out: list[str] = []
    for sec_name, items in buckets.items():
        if items:
            out.append(f"### {sec_name}")
            out.extend(items[:15])
            out.append("")
    if not out:
        return "### Alterado\n" + "\n".join(summarize_fallback(version, source_text))
    return "\n".join(out).strip()


def _find_existing_block_bounds(lines: list[str], targets: set[str]) -> tuple[int, int]:
    start_idx = -1
    for i, line in enumerate(lines):
        if not re.match(r"^#\s+\[", line):
            continue
        if start_idx == -1:
            if any(t in line for t in targets):
                start_idx = i
        else:
            return start_idx, i
    return start_idx, len(lines)


def _find_changelog_insert_idx(lines: list[str]) -> int:
    for i, line in enumerate(lines):
        if line.startswith("# Changelog") or line.startswith("Todas as") or not line.strip():
            continue
        if line.startswith("# ["):
            return i
    return 0


def replace_or_prepend_changelog_section(
    changelog_text: str,
    version: str,
    tag: str,
    section_content: str,
    diff_label: str,
    replace_existing: bool = False,
) -> str:
    year = datetime.now(timezone.utc).year
    meta_note = f"> Comparação base: `{diff_label}`\n\n" if ".." in diff_label else ""
    cleaned_body = re.sub(r"^(?:>\s*Comparação base:[^\n]*\n+)+", "", section_content.strip())
    new_block = f"# [{version}] – {year}\n\n{meta_note}{cleaned_body}\n"

    lines = changelog_text.splitlines()
    if replace_existing:
        targets = {f"[{version}]", f"[{tag.lstrip('v')}]", f"[{tag}]"}
        start_idx, end_idx = _find_existing_block_bounds(lines, targets)
        if start_idx != -1:
            prefix = "\n".join(lines[:start_idx]).rstrip()
            suffix = "\n".join(lines[end_idx:]).lstrip()
            return f"{prefix}\n\n{new_block}\n{suffix}" if suffix else f"{prefix}\n\n{new_block}"

    insert_idx = _find_changelog_insert_idx(lines)
    if insert_idx == 0:
        return changelog_text.rstrip() + f"\n\n{new_block}"

    prefix = "\n".join(lines[:insert_idx]).rstrip()
    suffix = "\n".join(lines[insert_idx:]).lstrip()
    return f"{prefix}\n\n{new_block}\n{suffix}"


def update_readme_content(readme_text: str, version: str, bullets: list[str]) -> str:
    badge_ver = version.replace("-", "--")
    bullets_block = "\n".join(bullets)

    updated = re.sub(
        r"(README v)[0-9]+\.[0-9]+\.[0-9]+[^\s]*",
        rf"\g<1>{version}",
        readme_text,
        count=1,
    )
    updated = re.sub(
        r"(https://img\.shields\.io/badge/version-)[^)\s]+(-blue)",
        rf"\g<1>{badge_ver}\g<2>",
        updated,
        count=1,
    )
    section_pattern = re.compile(
        r"^## 🆕 Novidades da v[^\n]*\n[\s\S]*?(?=\n---)",
        re.MULTILINE,
    )
    replacement = f"## 🆕 Novidades da v{version}\n\n{bullets_block}\n"
    if section_pattern.search(updated):
        updated = section_pattern.sub(lambda _m: replacement, updated, count=1)

    return updated


def _parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Automate Termprism CHANGELOG.md, README.md, and release notes.")
    parser.add_argument(
        "--mode",
        choices=["release", "beta", "update-current"],
        default="release",
        help="Bot mode: release (STABLE), beta (CHANGELOG beta + notes), or update-current (refresh current version docs)",
    )
    parser.add_argument("--readme", default="README.md", help="Path to README.md")
    parser.add_argument("--version", required=True, help="Version string (e.g. 2.5.0-STABLE or 2.4.7-beta.1)")
    parser.add_argument("--tag", required=True, help="Git tag (e.g. v2.5.0 or v2.4.7-beta.1)")
    parser.add_argument("--changelog", default="CHANGELOG.md", help="Path to CHANGELOG.md")
    parser.add_argument("--notes", default="release_notes.md", help="Fallback notes file")
    parser.add_argument("--write-notes", default="", help="Write polished release notes to this path")
    parser.add_argument("--diff-range", default="", help="Optional range from commit e.g. '2.3.0..new'")
    parser.add_argument("--no-ai", action="store_true", help="Skip remote AI APIs and use local summarizer")
    parser.add_argument("--dry-run", action="store_true", help="Preview output without writing files")
    return parser.parse_args()


def _generate_changelog_section(
    args: argparse.Namespace,
    cl_version: str,
    diff_label: str,
    existing_cl_section: str,
    diff_context: str,
    raw_context: str,
    gh_token: str,
    gemini_key: str,
) -> tuple[str, str]:
    if args.mode == "update-current" and existing_cl_section and diff_context:
        if not args.no_ai:
            prompt_cl = build_update_current_changelog_prompt(cl_version, diff_label, existing_cl_section, diff_context)
            ai_cl, cl_method = _run_ai_with_priority(
                prompt_cl, gh_token, gemini_key, validate_changelog_markdown, max_tokens=1800
            )
            if ai_cl:
                return ai_cl, cl_method
        extra_local = build_changelog_fallback(cl_version, diff_context)
        return f"{existing_cl_section}\n\n{extra_local}", "preserve-plus-local"

    if raw_context and not args.no_ai:
        prompt_cl = build_changelog_prompt(cl_version, diff_label, raw_context, is_beta=(args.mode == "beta"))
        ai_cl, cl_method = _run_ai_with_priority(
            prompt_cl, gh_token, gemini_key, validate_changelog_markdown, max_tokens=1600
        )
        return (ai_cl or build_changelog_fallback(cl_version, raw_context)), cl_method

    return (existing_cl_section or build_changelog_fallback(cl_version, raw_context)), "fallback-local"


def _extract_version_headers(changelog_text: str) -> list[str]:
    headers: list[str] = []
    for line in changelog_text.splitlines():
        m = re.match(r"^#\s+(\[[^\]]+\])", line.strip())
        if m:
            headers.append(m.group(1))
    return headers


def _validate_changelog_integrity(
    cl_orig: str,
    cl_new: str,
    cl_version: str,
    tag: str,
    section_content: str,
    replace_existing: bool,
) -> tuple[bool, str]:
    body = (section_content or "").strip()
    if not body or not any(line.lstrip().startswith("- ") for line in body.splitlines()):
        return False, "seção gerada vazia ou sem itens em lista ('- ')"

    if f"[{cl_version}]" not in cl_new:
        return False, f"cabeçalho '# [{cl_version}]' ausente no resultado"

    target_tokens = {f"[{cl_version}]", f"[{tag.lstrip('v')}]", f"[{tag}]"}
    new_headers = set(_extract_version_headers(cl_new))
    for hdr in _extract_version_headers(cl_orig):
        if replace_existing and hdr in target_tokens:
            continue
        if hdr not in new_headers:
            return False, f"seção histórica '{hdr}' desapareceu"

    return True, "ok"


def _write_changelog_if_needed(
    changelog_path: Path,
    cl_version: str,
    tag: str,
    changelog_section: str,
    diff_label: str,
    replace_existing: bool,
) -> None:
    if not changelog_path.is_file():
        return
    cl_orig = changelog_path.read_text(encoding="utf-8")
    cl_new = replace_or_prepend_changelog_section(
        cl_orig, cl_version, tag, changelog_section, diff_label, replace_existing=replace_existing
    )
    if cl_new != cl_orig:
        ok, reason = _validate_changelog_integrity(
            cl_orig, cl_new, cl_version, tag, changelog_section, replace_existing
        )
        if not ok:
            print(f"[changelog-bot] Bloqueado por integridade estrutural: {reason}", file=sys.stderr)
            return
        changelog_path.write_text(cl_new, encoding="utf-8")
        print(f"[changelog-bot] {changelog_path} atualizado para {cl_version}")


def _generate_readme_bullets(
    args: argparse.Namespace,
    cl_version: str,
    diff_label: str,
    readme_source: str,
    gh_token: str,
    gemini_key: str,
) -> list[str]:
    bullets_ai: list[str] | None = None
    readme_method = "fallback-local"
    if readme_source and not args.no_ai:
        prompt_rm = build_readme_prompt(cl_version, diff_label, readme_source)
        bullets_ai, readme_method = _run_ai_with_priority(
            prompt_rm, gh_token, gemini_key, validate_readme_bullets, max_tokens=700
        )
    bullets = bullets_ai or summarize_fallback(cl_version, readme_source)
    print(f"[readme-bot] Resumo README gerado via: {readme_method} ({len(bullets)} itens)")
    return bullets


def _resolve_tokens(no_ai: bool) -> tuple[str, str]:
    if no_ai:
        return "", ""
    gh_token = os.environ.get("GITHUB_TOKEN", "").strip()
    gemini_key = os.environ.get("GEMINI_API_KEY", "").strip()
    print(f"[termprism-bot] GitHub Models (GITHUB_TOKEN): {'sim' if gh_token else 'não'}")
    print(f"[termprism-bot] Gemini API (GEMINI_API_KEY): {'sim' if gemini_key else 'não'}")
    return gh_token, gemini_key


def _write_final_outputs(
    args: argparse.Namespace,
    readme_path: Path,
    cl_version: str,
    diff_label: str,
    changelog_section: str,
    bullets: list[str],
) -> None:
    if args.mode != "beta":
        if not bullets or not all(b.strip().startswith("- ") for b in bullets):
            print("[readme-bot] Bloqueado: lista de novidades vazia ou inválida.", file=sys.stderr)
        else:
            orig_readme = readme_path.read_text(encoding="utf-8")
            new_readme = update_readme_content(orig_readme, cl_version, bullets)
            had_novidades = bool(re.search(r"^##\s+🆕\s+Novidades da v", orig_readme, re.MULTILINE))
            has_novidades = f"## 🆕 Novidades da v{cl_version}" in new_readme
            has_heading = "# " in new_readme or "<h1>" in new_readme
            if not has_heading or (had_novidades and not has_novidades) or "---" not in new_readme:
                print("[readme-bot] Bloqueado: estrutura essencial do README ausente.", file=sys.stderr)
            elif new_readme != orig_readme:
                readme_path.write_text(new_readme, encoding="utf-8")
                print(f"[readme-bot] {readme_path} atualizado para {cl_version}")

    if args.write_notes:
        kind_label = f" (Beta — {args.version})" if args.mode == "beta" else f" ({args.version})"
        range_line = f"\n> Comparação: `{diff_label}`\n" if ".." in diff_label else "\n"
        Path(args.write_notes).write_text(
            f"## Termprism {args.tag}{kind_label}\n{range_line}\n{changelog_section}\n", encoding="utf-8"
        )
        print(f"[termprism-bot] Notas atualizadas em {args.write_notes}")


def _load_diff_and_notes(
    args: argparse.Namespace,
    repo_dir: Path,
    cl_version: str,
    existing_cl_section: str,
) -> tuple[str, str, str]:
    base_ref, head_ref, diff_label = resolve_diff_endpoints(
        repo_dir, args.diff_range, args.tag, args.tag.lstrip("v"),
        mode=args.mode, has_existing_section=bool(existing_cl_section),
    )
    print(f"[termprism-bot] Modo: {args.mode} | Versão: {cl_version} | Comparação: {diff_label}")

    diff_context = collect_repo_diff_context(
        repo_dir, base_ref, head_ref, diff_label, include_readme=(args.mode == "update-current")
    )
    notes_path = Path(args.notes)
    notes_fallback = notes_path.read_text(encoding="utf-8").strip() if notes_path.is_file() else ""
    raw_context = diff_context or notes_fallback or existing_cl_section
    return diff_label, diff_context, raw_context


def main() -> int:
    args = _parse_args()
    readme_path = Path(args.readme)
    if not readme_path.is_file():
        print(f"Erro: {readme_path} não encontrado.", file=sys.stderr)
        return 1

    repo_dir = readme_path.resolve().parent
    changelog_path = Path(args.changelog)
    cl_version = args.tag.lstrip("v") if args.mode == "beta" else args.version
    existing_cl_section = (
        extract_changelog_section(changelog_path.read_text(encoding="utf-8"), cl_version, args.tag)
        if changelog_path.is_file()
        else ""
    )

    diff_label, diff_context, raw_context = _load_diff_and_notes(
        args, repo_dir, cl_version, existing_cl_section
    )
    gh_token, gemini_key = _resolve_tokens(args.no_ai)

    changelog_section = existing_cl_section
    if (not existing_cl_section) or (args.mode == "update-current"):
        changelog_section, cl_method = _generate_changelog_section(
            args, cl_version, diff_label, existing_cl_section, diff_context, raw_context, gh_token, gemini_key
        )
        print(f"[changelog-bot] Seção ({cl_version}) via: {cl_method}")
        if not args.dry_run:
            _write_changelog_if_needed(
                changelog_path, cl_version, args.tag, changelog_section, diff_label,
                replace_existing=(args.mode == "update-current" and bool(existing_cl_section)),
            )

    bullets = (
        _generate_readme_bullets(args, cl_version, diff_label, changelog_section or raw_context, gh_token, gemini_key)
        if args.mode != "beta"
        else []
    )

    if args.dry_run:
        print("\n=== CHANGELOG GERADO ===\n" + changelog_section)
        if bullets:
            print("\n=== README NOVIDADES ===\n" + "\n".join(bullets))
        return 0

    _write_final_outputs(args, readme_path, cl_version, diff_label, changelog_section, bullets)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

