# ADR-0001: Record decisions as ADRs

- **Status:** Accepted
- **Date:** 2026-12-14

## Context

Several people will work on this over several weeks, and the defense can include questions about any choice: language, numerical scheme, boundary handling, seeds. Reasons spread across chats are lost by then.

## Decision

Record every hard-to-reverse or non-obvious decision as a numbered ADR in `docs/adr/`, starting from `0000-template.md`.

## Alternatives considered

- **Notes in the report only:** the report explains results, not why the code is shaped the way it is, and is written at the end.
- **Nothing written down:** fine for one person, not for a team defending the work individually.

## Consequences

- Reasons for choices are easy to find and to cite in the report.
- A small cost per decision; a changed decision needs a new ADR that supersedes the old one.
