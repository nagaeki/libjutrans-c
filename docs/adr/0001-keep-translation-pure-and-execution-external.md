# Keep translation pure and execution outside the library

`libjutrans-c` will translate desired configuration into a Translation Plan
without reading live host state, modifying a machine, executing commands, or
persisting history. Keeping the library deterministic and free of privileged
operations makes translation independently testable and lets a Consumer own
host access, authentication, execution, and recovery.

## Considered Options

- Embed iptables execution and host access in the library.
- Accept current host state and calculate a convergent plan.
- Keep translation pure and return structured outputs for the Consumer.

## Consequences

The Consumer applies or stores the outputs and owns stale-plan policy, cleanup,
and recovery. The library cannot promise convergence, idempotent reapplication,
or rollback.
