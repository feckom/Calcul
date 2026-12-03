# Project Engineering, Git & Session Memory Rules

## 1. Local-Only Git & Auto-Commit Protocol
- **Local Repository:** Ensure a local Git repository (`.git`) is initialized (`git init`). Do not push to any remote or create remote repositories/PRs unless the user explicitly asks. Downloading third-party dependencies (e.g., a pinned release tag from GitHub) is allowed; vendor them into `third_party/` with their license file and record the exact version in `PROJECT_MEMORY.md`.
- **Ignore Hygiene:** Maintain a clean `.gitignore` from the very first commit (exclude build artifacts, binaries, `.cache/`, `.venv/`, `node_modules/`, temporary files, and OS metadata).
- **Mandatory Auto-Commits:** Automatically create a local `git commit` after every completed logical unit of work (e.g., initial scaffolding, new feature, bug fix, refactoring, or configuration update).
- **Verify Before Commit:** Never commit broken or unverified code. Run the project's build, compiler, or smoke test first to confirm everything compiles/runs cleanly.
- **Commit Messages:** Write concise, imperative commit messages in English using conventional prefixes (`feat:`, `fix:`, `refactor:`, `build:`, `docs:`, `chore:`).
- **Atomic Changes:** Keep commits focused on one logical change. Include updated memory/progress Markdown files in the same commit when state changes.

## 2. Persistent Session Memory
Preserve complete project continuity across separate sessions using two Markdown files in the project root:

1. `PROJECT_MEMORY.md` (Long-Term Architecture & Conventions)
   - Purpose, tech stack, compiler/runtime versions, build/run commands, directory layout, key architectural decisions, and solved edge cases.
   - Update whenever architecture, dependencies, or conventions change.

2. `AGENT_PROGRESS.md` (Short-Term State & Task Tracker)
   - Current working state, completed milestones, active/known bugs, and an ordered checklist of exact next steps.
   - Update after every milestone and before ending a session.

### Session Lifecycle Rules
- **At the Start of Every Session:**
  1. Read `PROJECT_MEMORY.md` and `AGENT_PROGRESS.md` (if missing, create them immediately).
  2. Run `git status` and `git log -n 5 --oneline` to verify repository state.
  3. Resume work based on `AGENT_PROGRESS.md` without re-asking already decided questions.
- **During & At the End of Every Session:**
  1. Keep `AGENT_PROGRESS.md` synchronized with reality so a fresh session can pick up seamlessly.
  2. Commit all code and updated `.md` memory files locally before finishing.

## 3. General Engineering Guardrails
- Keep the project self-contained and portable; avoid scattering configuration, caches, or dependencies into global user/system directories unless explicitly requested.
- Prefer clean, minimal, maintainable code without unnecessary third-party bloat.