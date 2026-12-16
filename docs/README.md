# Project memory

Where each kind of knowledge lives. Agents: read only what the task needs.

| Question | Where |
|---|---|
| What exactly does the assignment ask for? | [`10_practicas_metodos_numericos_2026-27.pdf`](10_practicas_metodos_numericos_2026-27.pdf); checklists in [`prd/`](prd/) |
| How is it graded, and when are the checkpoints? | [`rubric.md`](rubric.md); dates in [`roadmap.md`](roadmap.md) |
| What background reading is there for Problem 2? | [`references/`](references/), summarised in [PRD-0002](prd/0002-agents.md#references) |
| What does it do, and how do I run it? | [`../README.md`](../README.md) |
| How do we build it (stack, conventions, commands)? | [`../CLAUDE.md`](../CLAUDE.md) |
| Why was X chosen over Y? | [`adr/`](adr/): one file per decision |
| What is a planned feature meant to do? | [`prd/`](prd/): one file per larger feature |
| What's in progress and what comes next? | [`roadmap.md`](roadmap.md) |
| What changed, and when? | [`../CHANGELOG.md`](../CHANGELOG.md) |

## Lifecycle of a feature

1. **Idea** → a line under *Later* in `roadmap.md`.
2. **Larger feature** → a PRD in `prd/` (copy `prd/0000-template.md`). Small changes skip this.
3. **Started** → it moves to *Now* in `roadmap.md`, with the next step.
4. **A hard-to-reverse technical choice along the way** → an ADR in `adr/` (copy `adr/0000-template.md`).
5. **Shipped** → an entry in `CHANGELOG.md`, and the item leaves `roadmap.md`.

## Rules

- ADRs are never edited after they're accepted, except for their status line. A changed decision gets a new ADR that supersedes the old one.
- Number files in order: `0001-short-title.md`.
- If a document no longer matches the code, fix it or delete it. A stale document is worse than none.
