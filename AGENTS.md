# kalg agent notes

- `kalg` depends only on `ktypes`. Do not add `km`, `kt`, `kproc`, `ks`, or
  `kfs` as dependencies.
- Containers are not internally synchronized. Do not add hidden lock calls.
- Dynamic containers take an optional `struct kalg_allocator`; fixed modes use
  caller-provided storage and must not free it.
- All allocation-capable operations must return `kalg_status_t` and leave the
  container unchanged on failure. No panic or abort.
- Keep `kernel/*.c` freestanding: no libc includes, no direct `memcpy`/`memset`
  calls; use the private helpers in `kernel/kalg_internal.h`.
- `struct kalg_rbtree` contains an embedded sentinel and must not be copied or
  moved after initialization.
- `kalg_hash_node.link` is an intrusive hlist node; key fields must remain
  stable while the node is in the table.
- Do not edit `build/single-header/kalg.h`; run `make single-header` after
  changing the modular headers or kernel sources.
- Every new container/operation needs both fixed-storage and dynamic tests,
  including allocation-failure (OOM) paths and leak checks.
