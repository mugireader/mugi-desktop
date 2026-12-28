# Contributing to mugi-desktop

Short on purpose: if a rule here is wrong, change it in a PR, don't ignore it.

## 1. Setup (once per clone)

```sh
git config core.hooksPath .githooks   # enables the commit-msg check
```

## 2. Branches and pull requests

- `main` is always buildable. Features land through a PR from a `<author>/<slug>` branch, one ticket or spec stage per branch, squash-merged, and the **PR title becomes the commit on `main`**, so it must be a valid Conventional Commit. The PR body follows `.github/pull_request_template.md`.
- Exception (owner's delegation, 2026-12-27): the initial v1 of spec 001 was built straight on `main` as a series of Conventional Commits. From the next change on, use branches and PRs.

## 3. Commits: Conventional Commits 1.0

```
<type>(<scope>)!: <subject>

<body: why, not what>

Refs: FR-04, NFR-07
Closes #12
```

- **type:** `feat` · `fix` · `docs` · `test` · `refactor` · `perf` · `build` · `ci` · `chore` · `revert` · `style`
- **scope** (optional, one of): `player` · `subs` · `dict` · `ui` · `build` · `ci` · `specs` · `adr` · `skills` · `repo`
- **subject:** imperative, lower case, no trailing period, ≤ 72 characters for the whole header.
- **`!`** plus a `BREAKING CHANGE:` footer for anything that breaks stored data or a public interface.
- One logical change per commit. Spec and ADR changes go in their own commits (`docs(specs): …`), separate from code.

## 4. Spec-driven flow

Feature work follows `docs/specs/README.md` (skill: `sdd`): grill → requirements → design → plan → tickets → TDD.

- No code for a feature without an approved `requirements.md` and `design.md`.
- ADRs in `docs/adr/` are the source of truth for decisions. If code needs to contradict one, write the new ADR first.
- Terms come from `GLOSSARY.md`.
- Run `spec-trace` before closing a stage.

## 5. Testing

- **TDD** for tickets (skill: `tdd`): red, then green, one seam at a time, at the seams agreed in the design.
- Test names cite the requirement they verify (`FR-05 ...`).
- A bug fix starts with a failing test that reproduces it (skill: `diagnosing-bugs` for hard ones).
- Run `bin/test` (Qt Test, offscreen, no network) before every commit that touches `src/` or `tests/`. Setup and layers: `docs/testing.md`.

## 6. Definition of done

- it does what its acceptance criteria say
- tests and lint pass
- spec, ADR and glossary are updated if a decision or term changed
- the PR is merged with a conventional title
- the issue is closed
