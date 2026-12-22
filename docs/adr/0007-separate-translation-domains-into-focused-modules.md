# Separate Translation Domains into focused modules

`libjutrans-c` will organize each Translation Domain around its own concepts,
responsibilities, and public modules. A domain does not have to fit in one
header: the Firewall domain will initially be divided into `match`, `actions`,
`terms`, `filters`, and `attachments` modules behind
`<jutrans/firewall.h>`. This keeps growing policy concepts together instead of
spreading them across technical layers or accumulating them in one header.

The public modules will remain single-header modules with guarded
implementations. Modules under the Firewall domain will share
`JUTRANS_FIREWALL_IMPLEMENTATION`; they are not promised to compile on their
own. The installed shared and static libraries will continue to compile one
aggregate implementation unit, and the Translation Domains remain architectural
boundaries rather than separate libraries or C translation units.

## Considered Options

- Keep one large public header for every Translation Domain.
- Split Firewall into technical `model`, `schema`, and `parser` headers.
- Compile every Translation Domain as a separate C translation unit or library.
- Divide a growing domain into concept-focused public modules while retaining
  guarded single-header implementations and one aggregate library build.

## Consequences

- Firewall policy concepts can grow independently without turning
  `<jutrans/firewall.h>` into a second application.
- The Firewall subdivision is not a rigid rule: modules may be regrouped when
  that makes ownership or maintenance clearer.
- Generic configuration-tree helpers belong to the `config` domain rather than
  Firewall.
- Consumers continue to use the same aggregate build and header-only modes.
  Individual Firewall concept modules are not standalone implementation
  closures.
- Public names may change before the first release when the new boundaries make
  a clearer name available, such as describing interface ownership as a Filter
  Attachment.
- Tests mirror Translation Domains so test organization does not regress into
  one large file.
