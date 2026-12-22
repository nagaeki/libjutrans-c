# jutrans

This context describes how Junos-style configuration is represented and
translated into outputs that an embedding application can execute or store.

## Structure

**Translation Domain**:
A coherent part of the translation system that owns a set of related policy
concepts and responsibilities.
_Avoid_: translation unit, subsystem

## Roles and Outputs

**Consumer**:
An application that embeds `libjutrans-c`, constructs a **Translation Request**,
and decides what to do with a **Translation Plan**.
_Avoid_: backend, caller, host application

**Target**:
The output system for which a **Consumer** requests translation, such as
iptables or a future BIRD target.
_Avoid_: backend, driver, renderer

**Translation Request**:
The versioned input containing the **Target** and the Junos-style
configuration to interpret.
_Avoid_: request payload, config file

**Translation Plan**:
An ordered collection of typed outputs that a **Consumer** may execute or
store without the library acting on the host.
_Avoid_: command list, output, diff

**Command**:
A **Translation Plan** item identifying an executable, its argument vector,
and optional standard-input bytes.
_Avoid_: command line, shell command, script

## Configuration

**Junos-style Configuration**:
A hierarchical representation of network policy using Junos concepts and
names. It does not claim complete Junos compatibility.
_Avoid_: Juniper tree, Junos JSON, raw configuration

**Configuration Schema**:
A declaration of the valid paths, collection forms, and value types for a
part of a **Junos-style Configuration**.
_Avoid_: JSON schema, grammar

**Configuration Tree**:
The read-only parsed representation of configuration data that conforms to a
**Configuration Schema**.
_Avoid_: JSON model, syntax tree, config object

## Firewall Policy

**Basic Firewall Profile**:
The initial supported subset of stateless IPv4 ingress filtering: one
**Filter**, one **Filter Attachment**, ordered **Terms**, and explicit terminal
actions.
_Avoid_: basic firewall support, MVP rules

**Filter**:
A named, ordered collection of **Terms** evaluated as one policy.
_Avoid_: ruleset, policy, chain

**Term**:
One ordered set of **Match Conditions** and one **Terminal Action** within a
**Filter**.
_Avoid_: rule, policy rule

**Match Condition**:
A packet property that must hold before a **Term** applies its **Terminal
Action**.
_Avoid_: selector, criteria

**Terminal Action**:
The single accept, discard, or reject action that ends a **Term**.
_Avoid_: action, verdict

**Filter-End Discard**:
The unconditional discard applied after every **Term** in a **Filter** when no
**Term** matched.
_Avoid_: default deny, implicit rule

**Ingress Filter**:
A **Filter** applied to traffic entering an interface.
_Avoid_: input rule, inbound policy

**Filter Attachment**:
The association between an interface's IPv4 input path and an **Ingress
Filter**.
_Avoid_: binding, hook

## Target Mapping

**Managed Chain**:
A target firewall chain generated for one **Filter** and kept separate from
chains owned by the host.
_Avoid_: generated rule list, custom policy

**Insert Position**:
A one-based position in a built-in target chain where a managed jump is
placed.
_Avoid_: priority, precedence
