# Reject unsupported and ambiguous configuration

The library will accept only the complete 0.1.0 Basic Firewall Profile and will
reject unknown fields, unsupported features, malformed values, duplicate
identities, and incomplete structures with a stable status and configuration
path. It will never ignore an unsupported rule, emit a warning that permits
translation to continue, or produce a partial Translation Plan.

Every Term requires one explicit Terminal Action. An empty Filter is rejected,
and an applied Filter always ends with the Junos-style Filter-End Discard.

## Considered Options

- Ignore unsupported fields and generate the remaining rules.
- Emit warnings and continue translation.
- Reject the whole request unless every construct is supported.
- Allow omitted Term actions to default to accept.

## Consequences

Adding a Junos feature requires an explicit schema and mapping decision.
Inputs that are accepted have deterministic firewall behavior and cannot
silently weaken policy.
