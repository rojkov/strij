# Proposal

## Why

The only checked-in C++ dependency, `rigtorp/SPSCQueue.h`, sits in a top-level `rigtorp/` package while the other in-tree third-party material already lives under `third_party/` (`third_party/python/cloudpickle`). That leaves the repository with two homes for vendored code and requires a special-case mention of `rigtorp/` in tooling and notices. Consolidating it under `third_party/cpp/` gives one visible dependency home without changing how any dependency is fetched or built.

## What Changes

- Move the vendored SPSC queue source and its BUILD package from `rigtorp/` to `third_party/cpp/rigtorp/`, preserving file contents and history via `git mv`.
- Keep the `cc_library` target name `spsc_queue_lib`, its public visibility, and the existing `#include "rigtorp/SPSCQueue.h"` spelling by adding `include_prefix = "rigtorp"` to the moved BUILD target.
- Update the one dependent Bazel label in `src/common/core/logging/BUILD.bazel` from `//rigtorp:spsc_queue_lib` to `//third_party/cpp/rigtorp:spsc_queue_lib`.
- Update path references in `AGENTS.md` and `THIRD_PARTY_NOTICES`, and reword the `tools/format_cpp.py` docstring (its pruning already works because it matches the `rigtorp` directory name at any depth).
- Non-goals: no changes to `MODULE.bazel`, `MODULE.bazel.lock`, root `BUILD.bazel` foreign-cc wrappers, `patches/`, `test/consumer/`, or `third_party/python/cloudpickle`.

No breaking changes are intended: the public Bazel target name and the include spelling stay stable. The internal label location changes, but there is no externally observable behavior change.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

None. This is a pure build-layout refactor with no spec-level behavior change; `skip_specs: true` is set in `.openspec.yaml` rather than inventing a requirement.

## Impact

- **Code/dependencies:** the vendored header moves; only the logging frontend's dep label changes.
- **Bazel:** the target becomes `//third_party/cpp/rigtorp:spsc_queue_lib`; repo rules, pins, and the lockfile are untouched.
- **Tooling/docs:** `tools/format_cpp.py` docstring, `AGENTS.md`, and `THIRD_PARTY_NOTICES` name the old location.
- **Consumers:** the logging library is reached through `@strij`, so external-module consumers need no redeclaration changes.
