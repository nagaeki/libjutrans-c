# libjutrans-c

`libjutrans-c` is a planned C99 library for translating Junos-style
hierarchical configuration into a deterministic Translation Plan that a
Consumer can execute or store.

The library is a pure translator. It does not inspect live host state, modify a
machine, execute commands, or own configuration history. A Consumer passes a
versioned JSON request and receives typed output describing what it should do.

## Project status

The 0.1.0 contract and architecture are documented here, in
[`SPEC.md`](SPEC.md), and in [`docs/adr/`](docs/adr/). The repository currently
implements the accept-only firewall translation tracer bullet: a minimal valid
Translation Request targets iptables and produces an owned Translation Plan
with one `iptables-restore --noflush` Command. Configuration decoding,
schemas, typed values, paths, and read-only tree navigation come from the
shared `libjuconf-c` library, vendored as the `external/libjuconf-c` submodule.

## Building and testing

```text
git submodule update --init --recursive
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The bundled `libjuconf-c` submodule is built by default. Set
`-DJUTRANS_USE_BUNDLED_LIBJUCONF=OFF` to consume an installed `juconf-c`
package instead.

## Planned 0.1.0 scope

- Accept a versioned hierarchical JSON request containing `format_version`,
  an explicit `target`, and `configuration`.
- Support one basic stateless IPv4 ingress firewall profile: one named filter,
  ordered terms, IPv4 address and TCP/UDP port matches, and explicit `accept`,
  `discard`, or `reject` actions.
- Translate the firewall profile into one structured `iptables-restore
  --noflush` command that rebuilds a dedicated `JUTRANS-*` chain and hooks it
  into `INPUT` and `FORWARD`.
- Reject unknown, malformed, or unsupported input instead of producing a
  partial Translation Plan.
- Share strict JSON decoding, Configuration Schema descriptors, typed values,
  paths, read-only Configuration Tree navigation, and schema validation with
  `libjuconf-c`.
- Keep firewall and future routing Translation Domains independently selectable
  through focused public headers and guarded implementations.

## Example request

```json
{
  "format_version": 1,
  "target": "iptables",
  "configuration": {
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
                    "protocol": "tcp",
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
}
```

## Example Translation Plan

The plan contains one command item:

```text
executable: iptables-restore
arguments:  --noflush
stdin:
*filter
:JUTRANS-edge-in - [0:0]
-A JUTRANS-edge-in -p tcp --dport 443 -j ACCEPT
-A JUTRANS-edge-in -j DROP
-I INPUT 1 -i eth0 -j JUTRANS-edge-in
-I FORWARD 1 -i eth0 -j JUTRANS-edge-in
COMMIT
```

The Consumer executes the command and owns cleanup or reapplication policy. The
library never invokes `iptables-restore`.

## Translation Domain boundaries

| Translation Domain | Public modules | Responsibility |
| --- | --- | --- |
| `plan` | `<jutrans/plan.h>` | Ordered Translation Plan and typed command items |
| `result` | `<jutrans/result.h>` | Statuses, diagnostics, optional plan ownership, and disposal |
| `config` | `<jutrans/config.h>` | Shared `libjuconf-c` read-only Configuration Tree, schema-driven parse adapter, and generic tree helpers |
| `request` | `<jutrans/request.h>` | Versioned request envelope parsing and ownership |
| `firewall` | `<jutrans/firewall.h>` and its concept modules | Firewall profile validation and read-only firewall model |
| `iptables` | `<jutrans/iptables.h>` | Firewall model to iptables Translation Plan |
| `jutrans` | `<jutrans/jutrans.h>` | Umbrella header and target-neutral dispatcher |

The Firewall domain is divided by policy concept into
`<jutrans/firewall/actions.h>`, `match.h`, `terms.h`, `filters.h`, and
`attachments.h`. `<jutrans/firewall.h>` is the normal entry point and composes
those modules. They share one implementation closure and do not compile
independently.

Future `routing` and `bird` Translation Domains will follow the same pattern
without pulling Firewall or iptables into Consumers that do not use them.

## Documentation

- [`SPEC.md`](SPEC.md): normative 0.1.0 design
- [`GLOSSARY.md`](GLOSSARY.md): project domain vocabulary
- [`docs/adr/`](docs/adr/): architectural decisions
- [`AGENTS.md`](AGENTS.md): repository guidance
- [`docs/agents/`](docs/agents/): issue-tracker and domain-doc conventions
