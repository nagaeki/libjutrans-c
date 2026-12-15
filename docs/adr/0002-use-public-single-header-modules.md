# Use public single-header modules

Each deep module will live in one public header under `include/jutrans/`, with
declarations followed by an implementation block guarded by a module macro or
the aggregate `JUTRANS_IMPLEMENTATION` macro. Modules will communicate only
through public APIs declared by the owning module, while the normal compiled
library will use one aggregate implementation translation unit.

## Considered Options

- Use conventional `.c`/`.h` pairs with private headers.
- Put all functionality in one monolithic header.
- Use one public header per module with guarded implementation and selected
  header-only compilation.

## Consequences

Firewall and future routing builds can select only the modules they need.
Cross-module boundaries remain explicit even when one translation unit
compiles every implementation. Installed declarations remain C99 and do not
expose private dependencies such as `json-c`.
