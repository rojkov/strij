# Tasks

## 1. Relocate the vendored package

- [x] 1.1 Move `rigtorp/` to `third_party/cpp/rigtorp/` with `git mv` (creating `third_party/cpp/` as needed) and verify `git status --short` reports renames of `SPSCQueue.h` and `BUILD.bazel` with no content changes.
- [x] 1.2 Add `include_prefix = "rigtorp"` to the moved `cc_library`, keeping `name = "spsc_queue_lib"`, `hdrs = ["SPSCQueue.h"]`, and public visibility, and verify `bazel build //third_party/cpp/rigtorp:spsc_queue_lib` succeeds.

## 2. Rewire the dependent target

- [x] 2.1 Replace `//rigtorp:spsc_queue_lib` with `//third_party/cpp/rigtorp:spsc_queue_lib` in `src/common/core/logging/BUILD.bazel` and verify `bazel build //src/common/core/logging:log_frontend_lib` still compiles `src/common/core/logging/log_frontend.hh` with its unchanged `#include "rigtorp/SPSCQueue.h"`.

## 3. Update path references

- [x] 3.1 Update the path mentions in `AGENTS.md` (line 36) and `THIRD_PARTY_NOTICES` (lines 17 and 204) to `third_party/cpp/rigtorp/SPSCQueue.h`, and verify a repository-wide search for the old `rigtorp/` location finds no stale references outside `openspec/` and the new path.
- [x] 3.2 Reword the `tools/format_cpp.py` module docstring so the vendored prune example is not tied to the old root path without changing pruning logic, and verify `python3 -m py_compile tools/format_cpp.py` succeeds and `make check_format` still excludes the moved header.

## 4. Integration verification

- [x] 4.1 Run `make check` and verify both include-purity and namespace-coherence checks pass after the move.
- [x] 4.2 Run `make test_consumer` and verify the external module resolves the framework's `spsc_queue_lib` dep through `@strij` with no consumer-side declaration changes.
- [x] 4.3 Run `make build` and `make test` and verify the full Bazel build and test suite pass with no references to the removed `//rigtorp` package.
