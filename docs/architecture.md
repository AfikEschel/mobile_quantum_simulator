# Architecture Decision: Simulation Backend

Status: chosen for the current prototype (December 2026).

## Context

The prototype needs a quantum circuit simulator that runs offline, first on a
laptop and later inside an iOS app. The same simulation core should be usable on
both. The current scope is small: a state-vector simulation with the gates X, H
and CNOT.

## Options

- **A: Custom C++ state-vector core** written for this project.
- **B: Reuse an existing C++ simulator** library.
- **C: Native Swift simulator** written for this project.

## Qualitative comparison

| Criterion | A: Custom C++ core | B: Existing C++ simulator | C: Native Swift simulator |
| --- | --- | --- | --- |
| Portability | High | Potentially high, depends on the library | Possible on Swift platforms; less direct reuse from C++ or embedded code |
| iOS integration | Needs a bridge or suitable interoperability | Depends on the library and its build system | Direct |
| Dependencies | Standard library only | Depends on the library | Potentially standard library only |
| Implementation effort | Moderate for the restricted gate set | Core may not need to be written; integration effort uncertain | Moderate for the restricted gate set |
| Control over implementation | High | Depends on library internals and API | High |
| Testability | Straightforward for a small core | Depends on the library API | Straightforward for a small core |
| Runtime and memory | Not yet measured | Not yet measured | Not yet measured |

This is a design-level assessment. It is not an empirical comparison, and no
specific external library was reviewed.

## Decision

Option A is used for the current prototype:

- Dependencies stay minimal (C++17 standard library only).
- The state representation and gate operations are fully visible and can be
  explained and tested directly.
- The same backend can be compiled for the laptop and, later, for iOS.

Tradeoffs:

- Custom code must be validated for correctness (see `tests/test_simulator.cpp`).
- An interoperability layer between C++ and Swift is still required for iOS
  integration. How this layer will be built has not been decided yet.

## Core design

- `QuantumSimulator` (`src/simulator.hpp`, `src/simulator.cpp`) holds the state
  and applies gates. It has no console I/O and no Apple-specific code.
- `src/main.cpp` (terminal demo) and `tests/test_simulator.cpp` (tests) are
  separate executables that use the same core.

### State representation

An n-qubit register is stored as 2^n complex amplitudes in
`std::vector<std::complex<double>>`. The register starts in |00...0>
(amplitude 1 at index 0). Probabilities are computed on demand as
|amplitude|^2.

### Qubit indexing

Little-endian: qubit 0 is the least-significant bit of the basis index. Labels
are printed with the most significant bit on the left, so qubit 0 is the
rightmost character.

| Index | Label (2 qubits) | Qubit 1 | Qubit 0 |
| --- | --- | --- | --- |
| 0 | 00 | 0 | 0 |
| 1 | 01 | 0 | 1 |
| 2 | 10 | 1 | 0 |
| 3 | 11 | 1 | 1 |

### Gate application

For a gate on qubit q, the bit mask is `1 << q`. The loop visits each index `i`
whose q-bit is 0 and updates it together with its partner `i | mask`. Each
amplitude pair is therefore processed exactly once, in place.

- X: swap the two amplitudes of the pair.
- H: `(a0, a1) -> ((a0 + a1)/sqrt(2), (a0 - a1)/sqrt(2))`. Signs and complex
  phases are kept, which is necessary for interference (H H = identity).
- CNOT(control, target): swap the pair on the target bit only when the control
  bit of the index is 1.

Each gate costs O(2^n) time.

### Validation and limits

- Qubit count must be between 1 and 20, otherwise `std::invalid_argument`. The
  count is checked before any shift or allocation.
- Qubit indices outside `[0, n-1]` throw `std::out_of_range`.
- CNOT with equal control and target throws `std::invalid_argument`.

The limit of 20 qubits is a conservative prototype guard. With 16-byte complex
doubles (typical), the amplitudes alone need 2^20 x 16 bytes = 16 MiB. This is
theoretical amplitude storage, not measured process memory, and not a measured
limit for mobile devices.
