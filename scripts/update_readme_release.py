#!/usr/bin/env python3
"""Update README.md version markers, Shields.io badge, and summarized changelog for NeonX releases."""

from __future__ import annotations

import argparse
import json
import os
import re
import sys
import urllib.error
import urllib.request
from pathlib import Path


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
    # Remove trailing code-fence artifacts if any
    s = s.strip("`").strip()
    if len(s) < 6:
        return None
    return s


def validate_ai_bullets(text: str) -> list[str] | None:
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


def build_ai_prompt(version: str, source_text: str) -> str:
    return (
        f"Você é o bot inteligente de engenharia e release do projeto NeonX (engine de shaders de terminal em C).\n"
        f"Sua tarefa é analisar as mudanças ocorridas desde a última versão estável até a nova versão ({version}),\n"
        f"comparando o CHANGELOG.md e o histórico recente fornecido abaixo.\n\n"
        f"Com base nisso, gere entre 1 e 6 tópicos curtos, profissionais e de alto impacto em Português (pt-BR)\n"
        f"para a seção 'Novidades da versão' do README.md.\n\n"
        f"Regras obrigatórias:\n"
        f"- Use SOMENTE linhas no formato exato: - **Título descritivo** — resumo técnico direto em até 1 linha\n"
        f"- Traduza commits crus ou textos informais em descrições claras, elegantes e corretas\n"
        f"- Agrupe melhorias correlatas em tópicos unificados\n"
        f"- NÃO invente recursos que não estejam no texto-fonte\n"
        f"- NÃO escreva título, introdução, conclusão ou blocos de código (```)\n\n"
        f"Texto-fonte / Histórico de mudanças:\n{source_text[:12000]}"
    )


def _http_err_detail(exc: Exception) -> str:
    if isinstance(exc, urllib.error.HTTPError):
        body = ""
        try:
            body = exc.read(300).decode("utf-8", errors="ignore").replace("\n", " ").strip()
        except Exception:
            pass
        return f"HTTP {exc.code}" + (f": {body[:160]}" if body else "")
    return type(exc).__name__


_EXCLUDED_MODEL_TOKENS = (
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


def _rank_gemini_model(model_id: str) -> tuple[int, int, int, int]:
    """Higher tuple = better candidate for fast, low-cost text summarization."""
    m = model_id.lower()
    m_ver = re.search(r"gemini-(\d+)(?:\.(\d+))?", m)
    maj = int(m_ver.group(1)) if m_ver else 0
    min_v = int(m_ver.group(2)) if (m_ver and m_ver.group(2)) else 0

    tier = 0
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
            if any(tok in lower for tok in _EXCLUDED_MODEL_TOKENS):
                continue
            candidates.append(model_id)
        candidates.sort(key=_rank_gemini_model, reverse=True)
        return candidates
    except Exception as exc:
        print(f"[readme-bot] Falha ao listar modelos Gemini ({_http_err_detail(exc)}).", file=sys.stderr)
        return []


def _call_gemini_generate(model_id: str, prompt: str, api_key: str, with_thinking_zero: bool) -> tuple[list[str] | None, int | None, str]:
    url = f"https://generativelanguage.googleapis.com/v1beta/models/{model_id}:generateContent"
    gen_cfg: dict[str, object] = {"temperature": 0.2, "maxOutputTokens": 1024}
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
        with urllib.request.urlopen(req, timeout=20) as resp:
            data = json.loads(resp.read().decode("utf-8"))
        parts = data.get("candidates", [{}])[0].get("content", {}).get("parts", [])
        text = "\n".join(p.get("text", "") for p in parts if isinstance(p, dict))
        return validate_ai_bullets(text), 200, ""
    except urllib.error.HTTPError as exc:
        return None, exc.code, _http_err_detail(exc)
    except (urllib.error.URLError, TimeoutError, ValueError, KeyError, IndexError) as exc:
        return None, None, _http_err_detail(exc)


def summarize_with_gemini(version: str, source_text: str, api_key: str) -> list[str] | None:
    prompt = build_ai_prompt(version, source_text)
    env_model = os.environ.get("GEMINI_MODEL", "").strip()
    seed_models = ([env_model] if env_model else []) + [
        "gemini-4-hydrogen",
        "gemini-3.5-flash-lite",
        "gemini-3-flash-preview",
        "gemini-2.5-flash-lite",
    ]
    tried: set[str] = set()
    discovered: list[str] | None = None

    queue = list(dict.fromkeys(seed_models))
    while queue:
        model_id = queue.pop(0)
        if not model_id or model_id in tried:
            continue
        tried.add(model_id)

        bullets, status, err = _call_gemini_generate(model_id, prompt, api_key, with_thinking_zero=True)
        if status == 400 and "thinking" in err.lower():
            bullets, status, err = _call_gemini_generate(model_id, prompt, api_key, with_thinking_zero=False)

        if bullets:
            print(f"[readme-bot] Gemini modelo usado: {model_id}")
            return bullets

        if status in (401, 403):
            print(f"[readme-bot] Chave Gemini sem permissão ({err}).", file=sys.stderr)
            return None

        if status == 404 and discovered is None:
            discovered = _discover_gemini_models(api_key)
            if discovered:
                print(f"[readme-bot] Modelos Gemini ativos detectados: {', '.join(discovered[:5])}")
                for dm in discovered[:5]:
                    if dm not in tried and dm not in queue:
                        queue.append(dm)
        elif err:
            print(f"[readme-bot] Gemini ({model_id}) falhou: {err}", file=sys.stderr)

    print("[readme-bot] Nenhum modelo Gemini retornou tópicos válidos; tentando próximo método.", file=sys.stderr)
    return None


def summarize_with_github_models(version: str, source_text: str, token: str) -> list[str] | None:
    url = "https://models.github.ai/inference/chat/completions"
    prompt = build_ai_prompt(version, source_text)
    payload = {
        "model": "openai/gpt-4o-mini",
        "messages": [{"role": "user", "content": prompt}],
        "temperature": 0.2,
        "max_tokens": 800,
    }
    req = urllib.request.Request(
        url,
        data=json.dumps(payload).encode("utf-8"),
        headers={
            "Content-Type": "application/json",
            "Authorization": f"Bearer {token}",
        },
        method="POST",
    )
    try:
        with urllib.request.urlopen(req, timeout=20) as resp:
            raw = resp.read().decode("utf-8", errors="ignore")
        data = json.loads(raw)
        text = data.get("choices", [{}])[0].get("message", {}).get("content", "")
        bullets = validate_ai_bullets(text)
        if bullets:
            return bullets
        print("[readme-bot] GitHub Models respondeu sem tópicos válidos.", file=sys.stderr)
    except (urllib.error.URLError, urllib.error.HTTPError, TimeoutError, ValueError, KeyError, IndexError) as exc:
        print(f"[readme-bot] GitHub Models indisponível ({_http_err_detail(exc)}).", file=sys.stderr)
    return None


def trim_sentence(text: str, max_len: int = 135) -> str:
    text = re.sub(r"\s+", " ", text).strip()
    if len(text) <= max_len:
        return text
    # Prefer cutting at sentence / semicolon boundary if long enough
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


def summarize_fallback(version: str, source_text: str) -> list[str]:
    sections: dict[str, list[tuple[str, str]]] = {}
    current_sec = "Geral"
    for raw in source_text.splitlines():
        sec_m = re.match(r"^###\s+(.+)$", raw.strip())
        if sec_m:
            current_sec = sec_m.group(1).strip()
            continue
        m = re.match(r"^-\s+\*\*(.+?)\*\*\s*(?:[:—–-]\s*)?(.*)$", raw.strip())
        if m:
            title = m.group(1).rstrip(":").strip()
            desc = trim_sentence(m.group(2).strip()) if m.group(2).strip() else ""
            sections.setdefault(current_sec, []).append((title, desc))
            continue
        # Commit-log line fallback: "- feat: something (abc1234)"
        cm = re.match(r"^-\s+(.+?)(?:\s+\([0-9a-f]{7,}\))?$", raw.strip())
        if cm and not raw.strip().startswith("- **"):
            msg = cm.group(1).strip()
            if msg.lower().startswith("chore(release):"):
                continue
            if ":" in msg and len(msg.split(":", 1)[0]) <= 24:
                prefix, rest = msg.split(":", 1)
                sections.setdefault(current_sec, []).append((prefix.strip(), trim_sentence(rest.strip())))
            else:
                sections.setdefault(current_sec, []).append((trim_sentence(msg, 64), ""))

    picked: list[tuple[str, str]] = []
    # Round-robin across sections so Added / Optimized / Fixed are all represented
    sec_lists = [items[:] for items in sections.values() if items]
    while len(picked) < 5 and any(sec_lists):
        for lst in sec_lists:
            if lst and len(picked) < 5:
                picked.append(lst.pop(0))

    if not picked:
        return [f"- **Versão {version}** — atualizações de estabilidade, desempenho e correções gerais"]

    result: list[str] = []
    for title, desc in picked:
        if desc:
            result.append(f"- **{title}** — {desc}")
        else:
            result.append(f"- **{title}**")
    return result


def generate_changelog_content(version: str, source_text: str, api_key: str | None, gh_token: str | None) -> str:
    prompt = (
        f"Você é o bot especialista em release e CHANGELOG do projeto NeonX (engine de shaders de terminal em C).\n"
        f"Com base nas notas brutas ou histórico de commits da nova versão ({version}) fornecidos abaixo,\n"
        f"gere uma seção completa de CHANGELOG no formato oficial do projeto (estilo Keep a Changelog).\n\n"
        f"Regras obrigatórias:\n"
        f"- Divida em subseções apropriadas (ex: ### Adicionado, ### Otimizado, ### Corrigido, ### Alterado) usando a marcação correta do Markdown (###).\n"
        f"- Cada item deve ser uma linha iniciada por '- ' com formatação profissional em Português (pt-BR).\n"
        f"- NÃO inclua o cabeçalho principal `# [versão]` — gere apenas o conteúdo das subseções e tópicos.\n"
        f"- NÃO adicione introduções ou blocos de código (```).\n\n"
        f"Texto de referência / Histórico:\n{source_text[:12000]}"
    )

    raw_output = ""
    # Try Gemini first if key available
    if api_key:
        env_model = os.environ.get("GEMINI_MODEL", "").strip()
        seed_models = ([env_model] if env_model else []) + [
            "gemini-4-hydrogen",
            "gemini-3.5-flash-lite",
            "gemini-3-flash-preview",
            "gemini-2.5-flash-lite",
        ]
        tried: set[str] = set()
        discovered: list[str] | None = None
        queue = list(dict.fromkeys(seed_models))
        while queue:
            model_id = queue.pop(0)
            if not model_id or model_id in tried:
                continue
            tried.add(model_id)

            bullets, status, err = _call_gemini_generate(model_id, prompt, api_key, with_thinking_zero=True)
            if status == 400 and "thinking" in err.lower():
                bullets, status, err = _call_gemini_generate(model_id, prompt, api_key, with_thinking_zero=False)

            if bullets:
                raw_output = "\n".join(bullets)
                print(f"[changelog-bot] Gemini modelo usado para CHANGELOG: {model_id}")
                break
            if status == 404 and discovered is None:
                discovered = _discover_gemini_models(api_key)
                if discovered:
                    for dm in discovered[:5]:
                        if dm not in tried and dm not in queue:
                            queue.append(dm)

    # Try GitHub Models if Gemini didn't succeed
    if not raw_output and gh_token:
        url = "https://models.github.ai/inference/chat/completions"
        payload = {
            "model": "openai/gpt-4o-mini",
            "messages": [{"role": "user", "content": prompt}],
            "temperature": 0.2,
            "max_tokens": 1000,
        }
        req = urllib.request.Request(
            url,
            data=json.dumps(payload).encode("utf-8"),
            headers={"Content-Type": "application/json", "Authorization": f"Bearer {gh_token}"},
            method="POST",
        )
        try:
            with urllib.request.urlopen(req, timeout=20) as resp:
                data = json.loads(resp.read().decode("utf-8", errors="ignore"))
            raw_output = data.get("choices", [{}])[0].get("message", {}).get("content", "")
            if raw_output:
                print("[changelog-bot] GitHub Models usado para CHANGELOG.")
        except Exception:
            pass

    # Fallback structure if AI didn't return text
    if not raw_output or len(raw_output.strip()) < 15:
        fallback_bullets = summarize_fallback(version, source_text)
        raw_output = "### Adicionado\n" + "\n".join(fallback_bullets)

    return raw_output.strip()


def prepend_changelog_section(changelog_text: str, version: str, section_content: str) -> str:
    header = f"# [{version}] – 2026"
    new_block = f"{header}\n\n{section_content}\n"

    lines = changelog_text.splitlines()
    insert_idx = 0
    for i, line in enumerate(lines):
        if line.startswith("# Changelog") or line.startswith("Todas as"):
            continue
        if line.strip() == "":
            continue
        if line.startswith("# ["):
            insert_idx = i
            break

    if insert_idx == 0:
        # Append nicely if no other version header found
        return changelog_text.strip() + f"\n\n{new_block}\n"

    # Insert right before the previous version block with spacing
    prefix = "\n".join(lines[:insert_idx]).rstrip()
    suffix = "\n".join(lines[insert_idx:]).lstrip()
    return f"{prefix}\n\n{new_block}\n{suffix}"


def update_readme_content(readme_text: str, version: str, bullets: list[str]) -> str:
    badge_ver = version.replace("-", "--")
    bullets_block = "\n".join(bullets)

    # 1. Header comment: README vX.Y.Z-STABLE
    updated = re.sub(
        r"(README v)[0-9]+\.[0-9]+\.[0-9]+[^\s]*",
        rf"\g<1>{version}",
        readme_text,
        count=1,
    )

    # 2. Shields.io version badge
    updated = re.sub(
        r"(https://img\.shields\.io/badge/version-)[^)\s]+(-blue)",
        rf"\g<1>{badge_ver}\g<2>",
        updated,
        count=1,
    )

    # 3. Section "## 🆕 Novidades da v..." up to the next "---" separator
    section_pattern = re.compile(
        r"^## 🆕 Novidades da v[^\n]*\n[\s\S]*?(?=\n---)",
        re.MULTILINE,
    )
    replacement = f"## 🆕 Novidades da v{version}\n\n{bullets_block}\n"
    if section_pattern.search(updated):
        updated = section_pattern.sub(lambda _m: replacement, updated, count=1)

    return updated


def main() -> int:
    parser = argparse.ArgumentParser(description="Update README.md version, badge, and changelog summary.")
    parser.add_argument("--readme", default="README.md", help="Path to README.md")
    parser.add_argument("--version", required=True, help="Release version string (e.g. 2.3.1-STABLE)")
    parser.add_argument("--tag", required=True, help="Git tag (e.g. v2.3.1)")
    parser.add_argument("--changelog", default="CHANGELOG.md", help="Path to CHANGELOG.md")
    parser.add_argument("--notes", default="release_notes.md", help="Fallback notes file")
    parser.add_argument("--no-ai", action="store_true", help="Skip remote AI APIs and use local summarizer")
    parser.add_argument("--dry-run", action="store_true", help="Print updated section without writing README.md")
    args = parser.parse_args()

    readme_path = Path(args.readme)
    if not readme_path.is_file():
        print(f"Erro: {readme_path} não encontrado.", file=sys.stderr)
        return 1

    source_text = ""
    changelog_path = Path(args.changelog)
    if changelog_path.is_file():
        source_text = extract_changelog_section(
            changelog_path.read_text(encoding="utf-8"), args.version, args.tag
        )

    if not source_text:
        notes_path = Path(args.notes)
        if notes_path.is_file():
            source_text = notes_path.read_text(encoding="utf-8").strip()

    if not source_text and changelog_path.is_file():
        # Final fallback: latest section at top of CHANGELOG.md
        text = changelog_path.read_text(encoding="utf-8")
        m = re.search(r"^#\s+\[([^\]]+)\]", text, re.MULTILINE)
        if m:
            source_text = extract_changelog_section(text, m.group(1), m.group(1))

    bullets: list[str] | None = None
    method = "fallback-local"
    gemini_key = os.environ.get("GEMINI_API_KEY", "").strip()
    gh_token = os.environ.get("GITHUB_TOKEN", "").strip()

    if source_text and not args.no_ai:
        print(f"[readme-bot] GITHUB_TOKEN / GitHub Models disponível: {'sim' if gh_token else 'não'}")
        print(f"[readme-bot] GEMINI_API_KEY configurada: {'sim' if gemini_key else 'não'}")

        # Try GitHub Models (GPT-4o-mini) first for top-tier formatting and summarization
        if gh_token:
            bullets = summarize_with_github_models(args.version, source_text, gh_token)
            if bullets:
                method = "github-models"

        # Fallback to Gemini if GitHub Models didn't return bullets
        if not bullets and gemini_key:
            bullets = summarize_with_gemini(args.version, source_text, gemini_key)
            if bullets:
                method = "gemini-api"

    if not bullets:
        bullets = summarize_fallback(args.version, source_text)

    # 1. Update README.md
    print(f"[readme-bot] Resumo README gerado via: {method} ({len(bullets)} itens)")
    original_readme = readme_path.read_text(encoding="utf-8")
    updated_readme = update_readme_content(original_readme, args.version, bullets)

    # 2. Update CHANGELOG.md (prepend structured version changelog)
    changelog_updated = False
    if changelog_path.is_file():
        cl_text = changelog_path.read_text(encoding="utf-8")
        target_header = f"# [{args.version}]"
        if target_header not in cl_text:
            print(f"[changelog-bot] Gerando seção formal para {args.version} no CHANGELOG.md...")
            sec_content = generate_changelog_content(args.version, source_text, gemini_key if not args.no_ai else None, gh_token if not args.no_ai else None)
            new_cl_text = prepend_changelog_section(cl_text, args.version, sec_content)
            if new_cl_text != cl_text:
                changelog_path.write_text(new_cl_text, encoding="utf-8")
                changelog_updated = True
                print(f"[changelog-bot] {changelog_path} atualizado com sucesso.")

    if args.dry_run:
        print("\n--- README Bullets ---")
        print("\n".join(bullets))
        return 0

    if updated_readme != original_readme:
        readme_path.write_text(updated_readme, encoding="utf-8")
        print(f"[readme-bot] {readme_path} atualizado para {args.version}")
    else:
        print(f"[readme-bot] {readme_path} já estava atualizado.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
