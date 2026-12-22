# libjutrans-c — 0.1.0 design specification

## Status

- Design status: 0.1.0 contract defined; accept-only tracer bullet implemented
- Primary language: C99
- Deliverable: reusable, in-process C library
- Initial Target: iptables
- Package version: 0.1.0
- JSON request format version: 1
- Public C ABI version: 1
- Shared Configuration dependency: `libjuconf-c`, public through read-only headers
- JSON implementation dependency: `json-c`, private to implementation blocks

This document defines the intended 0.1.0 behavior and is the normative source
for implementation.

## Summary

`libjutrans-c` accepts a versioned JSON Translation Request containing:

1. a Junos-style firewall configuration; and
2. an explicit Target identifying the output system.

It returns a Translation Plan containing typed outputs for the Consumer to
execute or store.

The library is a pure translator. It does not inspect live host state, modify a
machine, run commands, or own configuration history. For 0.1.0, the only
supported Target is iptables, and the only supported configuration profile is
one basic stateless IPv4 ingress filter.

## Goals

- Provide a small, embeddable C99 API that never exposes `json-c` types.
- Translate a deliberately narrow Junos-style firewall profile with exact
  failure for unsupported or malformed input.
- Preserve ordered term semantics and the Junos-style Filter-End Discard.
- Produce a deterministic Translation Plan that a Consumer can inspect or
  execute directly without a shell.
- Keep firewall and future routing modules independently selectable.
- Enforce public API boundaries between deep modules.
- Keep translation independently testable from privileged execution.

## Non-goals

- Reading or modifying live firewall state.
- Authentication, host discovery, transport, privilege management, or process
  execution.
- Convergence against an existing ruleset, stale managed-chain cleanup, or
  idempotent reapplication.
- Durable Candidate, Revision, Commit, rollback, or history state.
- Editing, cloning, rendering, or persisting a Configuration Tree.
- Complete Junos configuration, XML, RPC, or CLI compatibility.
- IPv6, zones, stateful policy, NAT, routing, traffic shaping, logging,
  counters, policing, or ICMP-specific matches.
- Multiple filters, multiple attachments, detached filters, egress filters, or
  forwarding policy.
- BIRD or nftables Targets in 0.1.0.
- A diagnostic command-line program.
- Licensing and public distribution decisions.

## Versioning

Three version numbers are independent:

- The package or release version starts at `0.1.0`.
- The JSON request carries an integer `format_version` starting at `1`.
- Public versioned C descriptors and the shared library ABI use `1`.

Compatible packaging updates do not change the JSON format or ABI version.
Incompatible input or ABI changes require explicit version handling.

## System Boundary

### Consumer

A Consumer is the application embedding `libjutrans-c`. It:

- constructs the Translation Request;
- invokes the public library API;
- decides whether to execute, store, display, or reject the Translation Plan;
- owns shell or process invocation, host access, authentication, privilege,
  locking, retries, and stale-plan policy;
- removes previous managed hooks before reapplying a plan if it needs repeatable
  application.

### Target

A Target is the output system named in the request. `"iptables"` selects the
iptables target module in 0.1.0. The Target is not a network policy concept and
is not part of the Junos-style configuration subtree.

### Library

The library parses, validates, translates, and describes results. It performs
no external I/O, uses no process-global state or standard streams, and never
executes iptables.

## Translation Request

The request is exactly one UTF-8 JSON object with these keys:

```json
{
  "format_version": 1,
  "target": "iptables",
  "configuration": {}
}
```

Rules:

- `format_version` is required and must be the JSON integer `1`.
- `target` is required and must be a nonempty string. In 0.1.0 only the exact,
  case-sensitive value `"iptables"` is supported.
- `configuration` is required and must be a JSON object.
- No other root key is allowed. `metadata` is not accepted in 0.1.0.
- JSON must be valid UTF-8, contain exactly one value, and contain no trailing
  non-whitespace bytes.
- Duplicate object keys are rejected.
- Object key order is insignificant. Array order is significant.

The library never chooses a module by inspecting configuration shape. It reads
`target`, dispatches to the matching module, and reports
`JUTRANS_STATUS_UNSUPPORTED_TARGET` for an unknown Target.

## Configuration Shape

The complete 0.1.0 shape is:

```json
{
  "firewall": {
    "family": {
      "inet": {
        "filter": [
          {
            "name": "edge-in",
            "term": [
              {
                "name": "allow-https",
                "from": {
                  "source-address": "192.0.2.0/24",
                  "destination-address": "198.51.100.10",
                  "protocol": "tcp",
                  "source-port": 1024,
                  "destination-port": 443
                },
                "then": {
                  "accept": true
                }
              }
            ]
          }
        ]
      }
    }
  },
  "interfaces": {
    "interface": [
      {
        "name": "eth0",
        "unit": [
          {
            "name": "0",
            "family": {
              "inet": {
                "filter": {
                  "input": "edge-in"
                }
              }
            }
          }
        ]
      }
    ]
  }
}
```

### Cardinality and Unknown Fields

- `configuration` accepts only `firewall` and `interfaces`.
- `firewall`, `family`, and `inet` are singleton objects with only the keys
  shown above.
- `filter` is an array containing exactly one Filter in 0.1.0.
- `interfaces.interface` is an array containing exactly one interface.
- `unit` is an array containing exactly one unit named `"0"`.
- The sole Filter Attachment is at
  `interfaces.interface[0].unit[0].family.inet.filter.input` and must reference
  the defined Filter by name.
- A Filter must contain at least one Term. Its `term` array defines execution
  order.
- Filter names, Term names, and interface identities are unique in their
  respective collections.
- Unknown fields at every level are errors, not warnings.

### Names

- A Filter name is 1–20 bytes matching
  `[A-Za-z0-9_][A-Za-z0-9_.-]*`. It must fit the iptables chain limit after
  adding the `JUTRANS-` prefix.
- A Term name is a nonempty UTF-8 string without embedded NUL and must be
  unique within its Filter. Term names appear only in diagnostics.
- An interface name is 1–15 bytes matching
  `[A-Za-z0-9_][A-Za-z0-9_.-]*`. The name is used directly as the Linux ingress
  interface.
- The only supported unit name is `"0"`.
- Strings containing embedded NUL are rejected.

### Match Conditions

`from` is optional. When omitted, the Term matches every packet reaching the
supporting ingress hook. When present, `from` must be a nonempty object and may
contain at most one of each supported key:

- `source-address`: one IPv4 address or IPv4 CIDR prefix.
- `destination-address`: one IPv4 address or IPv4 CIDR prefix.
- `protocol`: exactly `"tcp"` or `"udp"`.
- `source-port`: one integer from 1 through 65535.
- `destination-port`: one integer from 1 through 65535.

Validation rules:

- A bare IPv4 address is equivalent to a `/32` prefix.
- IPv4 prefixes have prefix lengths 0 through 32.
- IPv4 addresses use strict dotted-decimal syntax; hostnames and IPv6 are
  rejected.
- Host bits set in a prefix are normalized to the network address for output.
- Ports require `protocol` to be present.
- Port values must be JSON integers, not strings, booleans, or floating point.
- Unknown match keys, arrays of match values, negation, port ranges, protocol
  numbers, service names, TCP flags, connection state, and ICMP-specific
  conditions are rejected.

### Terminal Actions

Every Term requires a `then` object containing exactly one of:

```json
{"accept": true}
```

```json
{"discard": true}
```

```json
{"reject": true}
```

Each value must be the JSON boolean `true`. Missing actions, `false`, multiple
actions, string or array actions, and unknown actions are rejected. The target
mapping is:

- `accept` → `ACCEPT`
- `discard` → `DROP`
- `reject` → plain `REJECT`

Junos permits a matching Term without an action to accept, but 0.1.0 rejects
that implicit behavior to avoid accidentally permitting traffic.

After all Terms, the Filter always has the Junos-style Filter-End Discard,
mapped to an unconditional `DROP`.

## Translation Plan and Result

### Result

`jutrans_result` is an opaque library-owned object containing:

- a stable `jutrans_status`;
- a human-readable message;
- an optional configuration path;
- an optional owned Translation Plan, present on top-level translation
  success.

Supported status values are explicitly assigned and append-only:

```c
typedef enum jutrans_status {
    JUTRANS_STATUS_OK = 1,
    JUTRANS_STATUS_INVALID_ARGUMENT = 2,
    JUTRANS_STATUS_INVALID_JSON = 3,
    JUTRANS_STATUS_INVALID_REQUEST = 4,
    JUTRANS_STATUS_UNSUPPORTED_FORMAT_VERSION = 5,
    JUTRANS_STATUS_UNSUPPORTED_TARGET = 6,
    JUTRANS_STATUS_INVALID_CONFIGURATION = 7,
    JUTRANS_STATUS_UNSUPPORTED_CONFIGURATION = 8,
    JUTRANS_STATUS_INTERNAL_ERROR = 9
} jutrans_status;
```

Status meanings:

- `INVALID_ARGUMENT`: null pointer, invalid ABI version, or incompatible
  descriptor size.
- `INVALID_JSON`: malformed JSON, duplicate keys, invalid UTF-8, or trailing
  content.
- `INVALID_REQUEST`: request root is not an object, a required root field is
  missing or has the wrong JSON type, or an unknown root field is present.
- `UNSUPPORTED_FORMAT_VERSION`: `format_version` is an integer other than `1`.
- `UNSUPPORTED_TARGET`: `target` is not a supported Target string.
- `INVALID_CONFIGURATION`: missing required fields, wrong types, invalid names
  or addresses, invalid ports, dependency failures, duplicate identities, wrong
  cardinality, or an attachment to an unknown Filter.
- `UNSUPPORTED_CONFIGURATION`: an unknown configuration field or a recognized
  but unsupported feature.
- `INTERNAL_ERROR`: allocation or unexpected implementation failure.

Configuration paths are the normalized paths produced by `libjuconf-c`. They
use slash-separated segments, with each ordered named-list item represented by
its identity value:

```text
/firewall/family/inet/filter/edge-in/term/allow-https/from/destination-port
```

Shared decoding and validation paths are preserved verbatim in `jutrans_result`.
Firewall-specific failures use the same normalized form. There are no warnings
in 0.1.0. Unsupported or uncertain input never produces a partial Translation
Plan.

### Plan

A `jutrans_plan` is an opaque ordered collection of typed plan items. The plan
records its Target. Item kinds are append-only; 0.1.0 defines only
`JUTRANS_PLAN_ITEM_COMMAND`:

- executable name;
- zero or more argument strings;
- optional standard-input bytes and length.

A future Target may add a file item without changing the plan container or
existing accessor types. File output is not implemented in 0.1.0.

Public plan accessors cover the Target, item count, item lookup, item kind, and
command executable, arguments, and standard input. `jutrans_plan_destroy()`
releases the plan and its owned strings.

### Result Construction and Ownership

Top-level request functions return a caller-owned `jutrans_result *`.
`jutrans_result_destroy()` releases the result and any plan it owns.

Component operations return an object handle and accept an optional
`jutrans_result **` error out-parameter. On success the out-parameter is set to
`NULL`; on failure it points to a caller-owned result with no plan.

The public result module also provides result creation, path setting, failure
updates, and plan attachment so modules can communicate through public APIs
only.

## Module Architecture

Each Translation Domain owns a coherent set of concepts and responsibilities.
A domain exposes one or more public modules under `include/jutrans/`. Each
public module contains declarations followed by an implementation block guarded
by the domain implementation macro or by the aggregate
`JUTRANS_IMPLEMENTATION` macro. Large domains may be divided into focused
concept modules rather than growing one header.

| Domain | Public module | Responsibility | Depends on |
| --- | --- | --- | --- |
| `plan` | `<jutrans/plan.h>` | Translation Plan, plan items, command accessors, disposal | Standard C only |
| `result` | `<jutrans/result.h>` | Statuses, diagnostics, optional plan ownership, `libjuconf` result mapping | `plan`, `juconf` result |
| `config` | `<jutrans/config.h>` | Schema-driven parse adapter over the shared read-only Configuration Tree and generic tree helpers | `result`, `juconf` read-only core |
| `request` | `<jutrans/request.h>` | Versioned request envelope parsing and access | `result`, `juconf` strict JSON decoder |
| `firewall` | `<jutrans/firewall.h>` | Firewall Domain entry point, Basic Firewall Profile parsing, and read-only model disposal | `config`, `result`, Firewall concept modules |
| `iptables` | `<jutrans/iptables.h>` | iptables Translation Plan generation | `request`, `firewall`, `plan`, `result` |
| `jutrans` | `<jutrans/jutrans.h>` | Umbrella include and target-neutral dispatcher | All 0.1.0 domains |

Dependencies between Translation Domains are one-way. Domains communicate only
through APIs declared in the owning domain's public headers. They must not call
another domain's private helpers, inspect another domain's opaque layout, or
free another domain's handle except through its public release function.

### Firewall Concept Modules

The Firewall Domain is divided into focused public modules by policy concept:

| Module | Responsibility |
| --- | --- |
| `<jutrans/firewall/actions.h>` | Terminal Action values, schema fragments, parsing, and access |
| `<jutrans/firewall/match.h>` | Match Condition schema fragments, validation, parsing, and access |
| `<jutrans/firewall/terms.h>` | Term model, schema fragments, parsing, and access |
| `<jutrans/firewall/filters.h>` | Filter model, schema fragments, validation, and access |
| `<jutrans/firewall/attachments.h>` | Filter Attachment schema, validation, parsing, and access |

`<jutrans/firewall.h>` includes these modules and owns their shared
implementation closure. The concept modules are not promised to compile or link
as independent implementations and do not have separate implementation macros.
The exact subdivision is a maintenance boundary and may be regrouped as the
domain evolves.

### Configuration Module

`libjuconf-c` owns the reusable Configuration Schema descriptors, strict JSON
decoding, typed values, normalized paths, read-only Configuration Tree
navigation, and schema validation. It supports object, map, ordered named list,
and leaf nodes plus string, signed integer, unsigned integer, boolean, and enum
leaves. List order is preserved, and identity values are unique.

`<jutrans/config.h>` re-exports the read-only `libjuconf-c` result, schema,
tree, and validation declarations. It does not include the optional edit module
or expose mutation, serialization, persistence, or locking operations. Its
`jutrans_config_parse()` adapter strictly decodes and fully validates JSON
against a schema, maps shared failures into `jutrans_result`, and preserves
their paths. It also exposes generic Configuration Tree helpers for building
configuration paths, reading validated scalar values, and reporting mapped
failures: `jutrans_config_append_path()`, `jutrans_config_read_string()`,
`jutrans_config_read_bool()`, `jutrans_config_read_int64()`, and
`jutrans_config_report()`. Schema-backed Translation Domains use these public
helpers instead of duplicating those mechanics or reaching into another
domain's implementation.

The firewall module defines a private Basic Firewall Profile schema through
these public descriptors. The shared decoder and validator enforce required
descendants, unknown fields, shapes, storage types, cardinality, and unique
list identities. Firewall-specific semantic and cross-field checks remain in
`libjutrans-c`. Future routing modules will define their own private schemas
without depending on firewall.

### Request Module

`<jutrans/request.h>` parses the root envelope, validates its exact keys and
types, retains the Target string, and retains the `configuration` object as
owned JSON bytes for the selected capability module. Strict JSON syntax, UTF-8,
trailing-content, and duplicate-key checks use the shared `libjuconf-c` strict
decoder. The module exposes no `json-c` objects publicly.

### Firewall Module

`<jutrans/firewall.h>` composes the Firewall concept modules, defines the root
Basic Firewall Profile schema through public `libjuconf-c` descriptors, and
parses configuration through the public `config` module. Domain checks such as
IPv4 CIDR syntax, port bounds, protocol-dependent ports, attachment references,
names, units, and terminal action semantics remain in the Firewall Domain. It
produces an opaque validated firewall model whose public read-only accessors
expose the Filter name, the Filter Attachment's interface name, and ordered
Term data, including each Match Condition and Terminal Action. The model
contains no iptables-specific concepts. The attachment accessor is
`jutrans_firewall_attachment_interface_name()`.

### iptables Module

`<jutrans/iptables.h>` translates the public firewall model into a Translation
Plan. It does not inspect the firewall model's private layout and does not
invoke iptables.

### Target-Neutral Front Door

`<jutrans/jutrans.h>` provides:

```c
jutrans_result *jutrans_translate_request(const char *json, size_t length);
```

It parses the request, reads `target`, dispatches through a static built-in
target table, and returns the common result. For 0.1.0 the table maps
`"iptables"` to the iptables module.

The iptables module provides both:

```c
jutrans_result *jutrans_iptables_translate_request(
    const char *json,
    size_t length);

jutrans_result *jutrans_iptables_translate(
    const jutrans_request *request);
```

The first accepts raw request JSON for firewall-only builds. The second accepts
an already parsed public request and is used by the dispatcher. Both reject a
Target other than `"iptables"`.

Component composition is also public:

- `jutrans_request_parse()` and request accessors;
- `jutrans_config_parse()` and read-only tree accessors;
- `jutrans_firewall_parse()` and read-only model accessors;
- `jutrans_iptables_plan()` to compile a validated firewall model into a plan.

### Implementation Macros

- `JUTRANS_PLAN_IMPLEMENTATION`
- `JUTRANS_RESULT_IMPLEMENTATION`
- `JUTRANS_CONFIG_IMPLEMENTATION`
- `JUTRANS_REQUEST_IMPLEMENTATION`
- `JUTRANS_FIREWALL_IMPLEMENTATION`
- `JUTRANS_IPTABLES_IMPLEMENTATION`
- `JUTRANS_IMPLEMENTATION`

Each implementation macro may be defined in exactly one C compilation unit.
`JUTRANS_FIREWALL_IMPLEMENTATION` enables the Firewall entry point and all
Firewall concept modules; the concept modules do not define separate
implementation macros. Selected-module header-only use requires the
implementation macros of declared dependencies. `JUTRANS_IMPLEMENTATION`
enables all installed 0.1.0 domains and the aggregate dispatcher. A
firewall-only Consumer can compile `result`, `plan`, `config`, `request`,
`firewall`, and `iptables` without future routing code.

## ABI and Memory Rules

- Declaration-only public headers compile as strict C99.
- Declaration-only headers never include `json-c` or expose `json-c` types.
- Public handles such as requests, plans, results, configuration trees, and
  firewall models are opaque.
- Public descriptors are versioned with `abi_version` and `struct_size`.
- Public enum values are explicitly assigned and append-only.
- ABI version is exposed as `JUTRANS_ABI_VERSION` with value `1`.
- Library-owned memory is released by the matching public release function.
- There are no process-global streams, mutable caches, or singleton objects.
- The shared library uses hidden visibility and exports only public symbols.

## iptables Mapping

### Managed Namespace

A Filter named `edge-in` maps to the Managed Chain `JUTRANS-edge-in`.

Modern iptables limits user-defined chain names to 28 characters, so filter
names beyond 20 characters are rejected rather than truncated or hashed.
Hashing or alternate shortening is deferred.

The library owns only generated `JUTRANS-*` chains and the exact managed input
and forward jump rules it emits. It must not change built-in policies or flush
unrelated chains.

### Translation Plan Command

The iptables module emits exactly one Command item:

```text
executable: iptables-restore
arguments:  --noflush
```

Its standard input is a deterministic UTF-8/ASCII restore document terminated
by a newline:

```text
*filter
:JUTRANS-edge-in - [0:0]
-A JUTRANS-edge-in -s 192.0.2.0/24 -d 198.51.100.10/32 -p tcp --sport 1024 --dport 443 -j ACCEPT
-A JUTRANS-edge-in -j DROP
-I INPUT 1 -i eth0 -j JUTRANS-edge-in
-I FORWARD 1 -i eth0 -j JUTRANS-edge-in
COMMIT
```

Formatting and ordering rules:

- The table is `filter`.
- The managed chain is declared and therefore flushed/rebuilt when it already
  exists under `--noflush`.
- Term rules follow in configuration order.
- Rule options appear in this fixed order when present:
  `-s`, `-d`, `-p`, `--sport`, `--dport`, `-j`.
- Addresses use canonical `<network>/<prefix>` form, including `/32` for bare
  addresses.
- Omitted Match Conditions emit no option.
- `reject` emits plain `-j REJECT` without `--reject-with`.
- The Filter-End Discard is always emitted as `-A <chain> -j DROP`.
- Both ingress hooks are inserted at position 1 of `INPUT` and `FORWARD`,
  match ingress interface with `-i`, and target the Managed Chain.
- Term names do not appear as comments.
- Output uses one LF per line, single ASCII spaces between tokens, and a final
  newline.

`iptables-restore --noflush` flushes a redeclared user-defined chain while
retaining other chains in the table. See the
[iptables-restore manual](https://man7.org/linux/man-pages/man8/iptables-restore.8.html).

### Application Preconditions

The plan does not detect existing rules, stale Managed Chains, or previous
managed jumps. Reapplying it can insert duplicate jumps. Before applying a new
plan for the same interface, the Consumer must remove previous managed hooks or
apply against a clean/dedicated hook namespace.

The library does not guarantee full-table convergence, idempotent application,
or rollback.

## Build and Packaging Plan

The implementation will use CMake 3.16+ and strict C99 with compiler extensions
disabled.

- Package and project name: `libjutrans-c`, version `0.1.0`.
- Submodule and public dependency: `libjuconf-c` at `external/libjuconf-c`.
  Set `JUTRANS_USE_BUNDLED_LIBJUCONF=OFF` to consume an installed `juconf-c`
  package instead.
- Private dependency: `json-c`, owned behind `libjuconf-c` and private request
  implementation blocks.
- Normal build: `libjutrans` shared library, SOVERSION `1`.
- Optional `JUTRANS_BUILD_STATIC=ON`: `libjutrans.a` from the same object code.
- CMake package: `jutrans-c`, targets `jutrans::jutrans` and optional
  `jutrans::jutrans_static`, with a `find_dependency` on `juconf-c`.
- pkg-config module: `libjutrans-c`, requiring `libjuconf-c` and keeping
  `json-c` private.
- Source tree: one aggregate C compilation unit,
  `src/jutrans_impl.c`, defining `JUTRANS_IMPLEMENTATION`.
- Installed headers: the seven top-level public headers and five Firewall
  concept headers under `<jutrans/...>`.
- Declaration-only installed headers do not include or expose `json-c`,
  `libjuconf-c`'s edit module, or the optional Junos layer.
- Header-only Consumers enable selected implementation macros and provide
  `json-c` and the `libjuconf` read-only library themselves.
- Separate compiled capability libraries for routing/firewall are deferred
  until routing exists and a concrete packaging need requires them.

## Test Plan

Implementation tests use public interfaces only and are grouped by Translation
Domain, with separate integration coverage through the target-neutral
dispatcher.

### Schema and Request

- Accept the complete valid request and a minimal valid request.
- Reject malformed JSON, trailing content, invalid UTF-8, duplicate keys, and
  empty input.
- Exercise the shared `libjuconf-c` conformance tests for schema descriptors,
  strict decoding, typed navigation, diagnostics, and invalid inputs.
- Reject missing, extra, mistyped, or unsupported root fields and version
  values.
- Reject unknown Targets and accept exact `"iptables"`.
- Reject wrong collection cardinalities and unknown fields at every level.

### Firewall Validation

- Accept one Filter, one interface, unit `"0"`, matching attachment, and
  ordered Terms.
- Exercise every supported Match Condition alone and in combination.
- Verify IPv4 `/0`, bare `/32`, non-host network, and host-bit normalization.
- Verify port boundaries 1 and 65535 and reject 0, 65536, non-integers, and
  ports without a protocol.
- Reject empty filters, duplicate Term names, bad Filter/interface names,
  overlong Filter names, unsupported units, unknown matches, and invalid action
  objects.
- Verify error statuses and configuration paths.

### Translation Plan

- Golden-test exact iptables restore output for `accept`, `discard`, and
  `reject`.
- Verify term order, omitted `from`, every match field, implicit final `DROP`,
  chain naming, both hooks, and position 1 insertion.
- Verify the plan has one Command item with executable `iptables-restore`,
  argument `--noflush`, and the expected standard input.
- Verify read-only accessors, invalid indices, and ownership disposal.

### Build and Packaging

- Compile every declaration-only header independently as strict C99.
- Verify public declarations do not include or expose `json-c`, mutation,
  serialization, or the optional Junos layer.
- Compile each selected implementation macro closure and the aggregate header.
- Test shared and optional static install consumers through CMake and
  pkg-config.
- Test a header-only Consumer that supplies `json-c`.

### Optional Linux Integration

When `iptables-restore` is available, feed generated payloads to
`iptables-restore --test --noflush`. Normal tests require neither root,
iptables, nor Linux.

## Documentation

- `README.md` provides purpose, status, scope, and examples.
- `SPEC.md` is the normative design.
- `GLOSSARY.md` defines domain vocabulary.
- `docs/adr/` records decisions that are costly to reverse, surprising without
  context, and the result of real tradeoffs.

## Deferred Decisions

- Metadata fields accepted by the request.
- Configurable Insert Position or other Target options.
- Hashing or alternate shortening of overlong Filter names.
- Multiple filters, attachments, egress, forwarding, IPv6, stateful matches,
  ICMP-specific matches, logging, counters, and NAT.
- Live-state observation, convergence, cleanup, idempotent reapplication, and
  rollback.
- Native nftables Target.
- Routing and BIRD File output.
- Separate compiled capability libraries.
- Diagnostic CLI and human-readable shell rendering.
- Thread-safety guarantees beyond independent opaque objects.
- Licensing and public distribution.
