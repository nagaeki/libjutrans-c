# Use structured Translation Plans and a common result

`libjutrans-c` will return an opaque Translation Plan made of ordered typed
items rather than a shell command string. The 0.1.0 item kind is a Command
containing an executable, an argument vector, and optional standard-input
bytes; a future Target can add a File item without changing the plan
container.

Top-level calls will return a common opaque result containing a stable status,
message, optional configuration path, and optional owned plan. Component calls
will report failures through the same result object. There are no warnings in
0.1.0.

## Considered Options

- Return one shell command string.
- Return Target-specific result types with no common front door.
- Return structured plan items inside a common result envelope.

## Consequences

Consumers can invoke commands without shell interpolation and can inspect or
store outputs without executing them. The library can dispatch different
Targets through one result type while allowing target-specific detail later.
