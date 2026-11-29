# ETHERTECH HOME — Foundry 0.1 (experimental)
GODSPEED + polished products + verified evolution. This is a separately configured native integration slice, not a replacement for canonical HOME. No simulated economy or needs loop participates in the foundry. Existing world/player features remain untouched.

## Source lock
- HOME: spiraletech/SPIRAL-OS-HOME @ 2a703f0b5a983569253b339454fd36dc7f22ae3c (C++20 world authority, L19 HAKUI projection, L23 GUFF cartridge, L25 synchronized vertical slice).
- GOLF-GUFF: spiraletech/GOLF-GUFF @ b17c940cdf43273245301b9d3cd5b350faf62094 (guff_core, SHA-256, governed inference and authority APIs).
- HAKUI canonical declaration: spiraletech/hakui @ 06a9d3e288a18fc8aaede8365d32a38360005f45 (README only).
- HAKUI gameplay reference: spiraletech/spiral-ether-tech @ d967d3e1002b69cbc81f9b75c97f1a9d139b1c44 (codex/hakui-v1.01-skate-embodiment); female lineage c03da5a02b3ac288186c6468b08b5ae2e8ce55a9. Actual native gameplay integration is deferred, not claimed.
- Relevant HAKUI source paths: src/core/HakuiApp.cpp, src/render/DebugWorldRenderer.cpp, src/camera/ThirdPersonCameraRig.cpp, src/social/ChatBubblePresentation.cpp, src/player/PlayerMovementController.cpp.

## Build (CMake 3.25+, C++20 compiler)
From HOME root:
```sh
cmake -S foundry -B build/foundry -DCMAKE_BUILD_TYPE=Release
cmake --build build/foundry --config Release --parallel
ctest --test-dir build/foundry -C Release --output-on-failure
```
A local GUFF checkout may be provided with -DGUFF_SOURCE_DIR=/path/to/GOLF-GUFF; verify it is at the pinned commit and clean before use. The default fetch needs GitHub network access.

## Vertical slice
Read an operator-specified regular file, verify its SHA-256 against an independently supplied digest, submit a bounded typed HOME consequence, project it through the existing HAKUI adapter and reject stale replay. A mismatched or unreadable artifact produces no world. No shell execution, network request, credential access, model inference or release action occurs in the executable.

The event is an integrity match only, not an authenticity or release certificate. The world is in memory. No autonomous background task or native graphics is claimed.

## R03 — Governed task execution
The artifact task now uses the pinned GUFF ClubhouseRegistry and ForgeAdapter. It registers exactly one in-process read-only operation, binds the input digest, requires an explicit invocation permission token, captures SHA-256 evidence and publishes HOME consequences only after Forge success. Run with an additional `--observe-only` argument to exercise denial before the callback is invoked. This token is a local test policy, not authenticated operator identity or a cryptographic delegation receipt. No external command, model inference or persistent job scheduling is implemented.
The 64 MiB file-size check and measured FORGE wall-time budget are cooperative checks, not a filesystem sandbox or hard preemptive deadline; concurrent file changes are not excluded.

## R04 — Mission journal (single-writer)
Optional persistent task lifecycle using the upstream GUFF SessionJournal:
```
ethertech-home-foundry <artifact-file> <expected-sha256> --journal <path> --mission <unique-id>
ethertech-home-foundry --inspect-journal <path>
```
Append a BEGIN before work and a COMMIT or ABORT with an audit digest before publishing success. Duplicate mission IDs, damaged journals and interrupted missions are blocked. Inspection reports record count, head digest and unresolved missions. Existing non-journal CLI remains supported. The journal is hash-chained but not signed, not protected against full rewrite, and not multi-writer safe. Use a trusted local path and a single process; flush is not power-loss atomic durability. The HOME projection remains ephemeral, and this is not a persistent queue or background worker. Audit digests are commitments to terminal evidence, not full evidence storage. Recovery requires explicit operator tooling; automatic recovery is deliberately not implemented.

## R05 — GLYPH semantic event projection
Typed operational events are rendered as legacy plain terminal lines or as schema-1 JSON Lines using the leading `--events-jsonl` option. Each line carries sequence, role, code, tone and detail. The plain representation remains the mission audit input. JSON is presentation only: it does not grant permissions or prove authenticity. CLI errors still use stderr; JSON mode additionally emits a typed rejection with the exit status. Output is buffered until the command exits; it is not a live event stream. Existing HAKUI chat presentation (layout, animation, reduced motion) is a design reference, not linked renderer code.

```
ethertech-home-foundry --events-jsonl <artifact-file> <expected-sha256> > events.jsonl
```
Open `glyph_view.html` locally and select the resulting JSONL file. The viewer has no network calls or execution capabilities; it presents imported events as untrusted records, not independently authenticated receipts.

## R06 — Headquarters projection
Open `home_city.html` locally and import one GLYPH JSONL trace. Seven selectable districts display only observed signals, with error/warning precedence so informational records cannot hide negative evidence. The inspector displays the original event details as text. Unknown event codes, role/tone mismatches and invalid sequences are rejected. Empty districts are unobserved, never assumed idle or completed. This is an offline, untrusted, single-trace view, not a live control plane, native renderer or authenticated receipt verifier. Node is optional for local builds; CI requires it to test both synthetic cases and real native output.

## Next gates
1. Run the existing HOME and GUFF test suites and this slice on Windows/Linux.
2. Integrate GOLF-GUFF KernelTaskRunner and authority receipts for allowlisted real work. No arbitrary model-generated commands or scope expansion.
3. Persist evidence-backed job states and receipts outside render code; distinguish queued/running/failed/verified/released.
4. Consume HOME projections in HAKUI via a dedicated adapter. Keep physical simulation in HAKUI, canonical state in HOME, visual manifestation in INOKUI and reasoning in GUFF.
5. Add AURA/GLYPH typed semantic events, accessible typography, deterministic district presentation and real product acceptance checks. The current terminal tags are an interim presentation, not the signature renderer.
6. Measure execution latency, verify regressions, and require explicit approval before release.

## Status
Experimental source baseline; upstream and integration build/test results must be recorded separately. No promotion of existing canon.
