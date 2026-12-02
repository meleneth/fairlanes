# GrandCentral

`GrandCentral` owns the simulation world and wires its top-level systems.
Only its own implementation and executable composition roots may name it.
The mandatory `fairlanes_architecture_check` enforces this rule in checked-in
and generated production sources. Tests can construct worlds at their fixture
composition boundary.

Executable bootstrap code injects [contexts](context.md) and explicit
operations into consumers. Each context defines which part of the world a
consumer can access and which log receives its output. The world owns the
registry, clock, accounts and top-level event subscriptions. Account and party
owners keep native combat logs in stable storage.

The world advances one logical beat per call. The desktop session owns the
terminal and its wall-clock pacing, while the regression runner advances the
same simulation through an injected beat operation. The desktop can observe
completed beats under the same frame lock used for advancement.

See the [engine build and embedding guide](../engine.md) for target boundaries
and lifetime requirements.
