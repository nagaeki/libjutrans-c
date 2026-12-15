# Own only managed iptables chains

For the 0.1.0 firewall profile, each Filter will map to a dedicated
`JUTRANS-<filter-name>` user-defined chain, and one structured
`iptables-restore --noflush` command will rebuild that chain and insert
interface-specific jumps at position 1 of `INPUT` and `FORWARD`. This preserves
unrelated chains and built-in policies while giving the Junos-style ingress
filter precedence over existing rules.

The library will reject Filter names that cannot produce a valid chain name
within iptables' 28-character limit rather than truncate or hash them.

## Considered Options

- Clear and rebuild the complete `filter` table.
- Insert generated rules directly into built-in chains.
- Generate a self-cleaning shell script that inspects host state.
- Rebuild only declared managed chains with `iptables-restore --noflush`.

## Consequences

The Consumer must remove previous managed hooks before reapplying a plan or
apply against a clean/dedicated hook namespace. Stale managed-chain cleanup,
convergence, and idempotent reapplication remain outside the library.
