# Select the Target in the translation request

Every Translation Request will contain `format_version`, an explicit `target`,
and `configuration`. The Target is required because translation cannot proceed
without choosing an output module, and the target-neutral dispatcher will map
the Target string to a module rather than guessing from configuration shape.

`metadata` is not part of the 0.1.0 request. It will be added only when the
library has a concrete reason to interpret or preserve it.

## Considered Options

- Put the Target inside the firewall or routing configuration subtree.
- Reserve a Target key inside metadata.
- Put the Target at the request root and dispatch from it.

## Consequences

The request is self-contained and unambiguous, and metadata stays absent until
needed. The same configuration cannot be translated to two Targets without
changing the request.
