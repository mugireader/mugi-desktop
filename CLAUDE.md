# Mugi Desktop

Linux desktop sibling of the Android app Mugi Reader (`../mugi-reader`): an mpv-based video player (libmpv) that draws subtitle lines as text, so words can be scanned by hover with Yomitan dictionaries (Japanese: Jitendex, Chinese: CC-CEDICT). Binary, package, `.desktop` and app id: `mugi`. See `README.md` and `docs/`.

## How we work: spec-driven development

- Run the `sdd` skill for any new feature or change of scope. The flow is grill → `requirements.md` → `design.md` → `plan.md` → tickets → TDD. Details are in `docs/specs/README.md`. This repo has its own specs, separate from mobile (spec 001 D-01).
- Requirement IDs (BR, FR, NFR, C, A, OQ) are permanent. Code, tests, tickets and design sections cite them. Run `spec-trace` before closing a spec stage.
- A decision that is hard to reverse, surprising, and a real trade-off goes in `docs/adr/` (format: `domain-modeling` skill). Domain terms go in `GLOSSARY.md`.
- Specs, code and identifiers are in English.
- Stack: C++17, Qt 6 (Quick, Quick Controls 2 Basic style, D-Bus), qmake6, libmpv through its render API (ADR-0002), `hoshidicts` as a git submodule built with CMake into a static library (ADR-0004). No WebEngine. Works on any Linux with Qt 6 and libmpv; Omarchy is optional (ADR-0006).
- **Start here when taking over:** `docs/handoff.md`.
- Owner context: `docs/context/owner-workflow.md`; the owner's desktop mpv setup: `~/.agents/skills/mpv-immersion/SKILL.md`. Android sibling: `../mugi-reader` (read-only reference for ported logic).

## Build and test

```sh
git submodule update --init --recursive   # hoshidicts and its dependencies
python3 tools/fixtures/build_fixtures.py  # test fixtures (needs ffmpeg), gitignored output
bin/build        # build/mugi
bin/test         # Qt Test, offscreen
```

## Repo rules (full text: `CONTRIBUTING.md`)

- Commits and PR titles use Conventional Commits: `<type>(<scope>): <subject>`, ≤ 72 chars, lower-case subject, no trailing period. Scopes: `player|subs|dict|ui|build|ci|specs|adr|skills|repo`. Requirement IDs go in a `Refs:` footer. Spec/ADR changes are committed separately from code. `.githooks/commit-msg` enforces this (`git config core.hooksPath .githooks`).
- Tests never reach the network. Never commit media, dictionary zips or secrets.
- Licenses: GPL-3.0-or-later. Code or data ported from mugi-reader, Hoshi Reader, Yomitan or other projects keeps its license and attribution (record it in an ADR).
- Never read or change the user's `~/.config/mpv` (D-06) or desktop config.

## Agent skills

### Issue tracker

GitHub Issues on the project repo via `gh`. Tickets cite their spec and requirement IDs. See `docs/agents/issue-tracker.md`.

### Domain docs

Single-context: `GLOSSARY.md` and `docs/adr/` at the repo root. See `docs/agents/domain.md`.

### Testing

`bin/test` runs everything offscreen. Layers and how to take screenshots: `docs/testing.md`.
