# Design

## Context

See `proposal.md` - Why for the motivation. The relevant current state is:

```
rigtorp/SPSCQueue.h  -- cc_library //rigtorp:spsc_queue_lib
                          |
                          +-- dep of //src/common/core/logging:log_frontend_lib
                                 |
                                 +-- #include "rigtorp/SPSCQueue.h"

third_party/python/cloudpickle/  -- existing vendored py_library
```

The header is vendored source (MIT, copyright retained in-file). It is fetched by neither Bzlmod nor `http_archive`, so the relocation does not touch `MODULE.bazel`, `MODULE.bazel.lock`, or the root `BUILD.bazel` foreign-cc wrappers. The logging library is part of the framework reached through `@strij`, so external consumers do not declare anything for this target.

## Goals / Non-Goals

**Goals:**

- Give in-tree third-party material one top-level home under `third_party/`.
- Preserve the source include spelling and the Bazel target name/visibility.
- Keep the diff to one moved package, one dependent label, and documentation/tooling path mentions.

**Non-Goals:**

- Changing dependency acquisition, pins, patches, or the external-consumer redeclaration set.
- Restructuring `third_party/python/cloudpickle` or introducing a `third_party/cpp/BUILD.bazel` package marker.
- Reformatting, rewriting, or upgrading the vendored header.

## Decisions

**1. Destination: `third_party/cpp/rigtorp/` (not flat `third_party/rigtorp/`).**
The existing vendored Python package lives at `third_party/python/cloudpickle`, so a `cpp/` language partition keeps the tree symmetric and leaves room for future C++ vendors. Flat placement was considered and rejected only for consistency, not for any build requirement. A `third_party/cpp/BUILD.bazel` is unnecessary: Bazel discovers each subpackage independently, and `bazel build //third_party/...` recurses through non-package directories.

**2. Preserve the include spelling with `include_prefix = "rigtorp"` on a raw `cc_library`.**

```
third_party/cpp/rigtorp/
  SPSCQueue.h    -> virtual include: rigtorp/SPSCQueue.h
  BUILD.bazel    cc_library(name = "spsc_queue_lib",
                            hdrs = ["SPSCQueue.h"],
                            include_prefix = "rigtorp",
                            visibility = ["//visibility:public"])
```

Alternatives considered:

- `includes = [".."]` would make all of `third_party/` an include root; it works but exposes more than the one header. Rejected.
- A physical `include/rigtorp/SPSCQueue.h` with `includes = ["include"]` avoids virtual includes but adds a directory for a single header. Rejected as unnecessary ceremony.
- `strij_cc_library` cannot supply the prefix: `strij_include_prefix()` only maps `include/` and `src/` packages. Using it would require widening the first-party macro for a vendored target. Rejected.

**3. Move with `git mv` and keep file contents byte-for-byte unchanged.**
This preserves rename detection and avoids mixing a license-header edit or reformat into a layout change.

**4. Leave the formatter logic alone.**
`tools/format_cpp.py` prunes directory *names*, including `rigtorp`, at any depth. The moved header therefore stays excluded from `make format` without a code change; only the module docstring's example path becomes stale and is reworded.

## Risks / Trade-offs

- [Include path regression] → Verify `bazel build //src/common/core/logging:log_frontend_lib` after the label edit; the include line itself stays unchanged.
- [Vendored header accidentally reformatted] → Confirm the `rigtorp` prune still applies at the new depth and run `make check_format` before finishing.
- [Stale path references in docs/notices] → Grep for `rigtorp/` outside `third_party/cpp/`; update `AGENTS.md`, `THIRD_PARTY_NOTICES`, and the formatter docstring.
- [External consumer breakage] → Run `make test_consumer`; the label moves inside `@strij`, so no consumer-side declaration should be needed.
- [Cosmetic deeper path] → `third_party/cpp/rigtorp` is one level longer than the old root path; accepted for tree consistency.

## Migration Plan

Single commit, no deployment or data migration:

1. `git mv rigtorp third_party/cpp/rigtorp` (or create the parent directory first).
2. Add `include_prefix = "rigtorp"` to the moved BUILD target; leave its name and visibility intact.
3. Point `src/common/core/logging/BUILD.bazel` at `//third_party/cpp/rigtorp:spsc_queue_lib`.
4. Update the path mentions in `AGENTS.md`, `THIRD_PARTY_NOTICES`, and the `tools/format_cpp.py` docstring.
5. Verify: targeted logging build, `make check_format`, `make check`, and `make test_consumer`.

Rollback is a revert of that commit; no generated files or external state are involved.

## Open Questions

None.
