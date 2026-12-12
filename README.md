# Mobile Quantum Simulator

Projektarbeit – FH JOANNEUM, Mobile Software Development
Winter Semester 2026/27

## Objective
Design, implement, and evaluate a lightweight quantum circuit
simulator running locally on a mobile iOS device.

## Planned Approach
- Research existing quantum simulation implementations
- Develop or adapt a lightweight C++ simulation backend
- Integrate the backend into an iOS application
- Validate correctness against reference results
- Benchmark execution time and memory usage

## Potential Extension
Explore Pauli Correlation Encoding (PCE) as a possible
application and research direction for the Bachelorarbeit.
PCE is not part of this prototype.

## Supervisor
Helmut Lindner

## Status
December 2026: a local C++ state-vector simulation core with a terminal demo
and automated reference tests is implemented and runs on a laptop.
iOS integration and benchmarks have not been done yet.

The backend choice (custom C++ core) is documented in
[docs/architecture.md](docs/architecture.md).

## Current Features
- C++17, standard library only, no Apple-specific code in the core
- State-vector simulation with `std::vector<std::complex<double>>`
- Gates: X, H, CNOT(control, target)
- Read-only access to amplitudes and basis-state probabilities
- Input validation: 1 to 20 qubits, gate indices in range, CNOT control ≠ target

### Qubit indexing
Little-endian: qubit 0 is the least-significant bit of the basis index.
Labels are printed with the most significant bit on the left, e.g. for two
qubits `|01>` means qubit 0 = 1 and qubit 1 = 0.

### Memory
A state vector of n qubits has 2^n amplitudes, so memory grows as O(2^n).
With 16-byte complex doubles (typical), the amplitudes alone need:

| Qubits | Amplitudes | Amplitude storage |
| --- | --- | --- |
| 5 | 32 | 512 B |
| 10 | 1,024 | 16 KiB |
| 15 | 32,768 | 512 KiB |
| 20 | 1,048,576 | 16 MiB |

These are theoretical values for the amplitude array only, not measured process
memory. The 20-qubit limit is a conservative prototype guard, not a measured
device limit.

## Project Structure
```
src/simulator.hpp       QuantumSimulator class (interface)
src/simulator.cpp       State vector and gate implementation
src/main.cpp            Terminal demonstration
tests/test_simulator.cpp  Automated reference tests
docs/architecture.md    Architecture decision and core design
```

## Build and Run
From the repository root (tested with Apple clang 16):

```sh
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -Wpedantic -O2 src/simulator.cpp src/main.cpp -o build/demo
clang++ -std=c++17 -Wall -Wextra -Wpedantic -O2 src/simulator.cpp tests/test_simulator.cpp -o build/test_simulator
./build/demo
./build/test_simulator
```

The demo runs two fixed circuits and prints probabilities computed by the core:

1. One qubit: H(0) on |0> → expected `0`: 0.5, `1`: 0.5
2. Bell state: H(0), CNOT(0,1) on |00> → expected `00`: 0.5, `01`: 0, `10`: 0, `11`: 0.5

## Tests
`tests/test_simulator.cpp` compares simulator results with analytical reference
values written by hand (for example ±1/√2). It uses no external framework,
prints PASS/FAIL per check and returns a nonzero exit code if any check fails.

- Tolerance: absolute 1e-6 (for complex amplitudes: magnitude of the difference)
- Non-finite values (NaN, infinity) count as failures

Covered cases:
- Initialization to |00>
- X on |0>, X applied twice
- H on |0> and |1> (signed amplitudes), H applied twice (interference)
- Qubit indexing, CNOT with active and inactive control, reversed orientation
- Bell state amplitudes and probabilities
- Normalization after a multi-gate circuit
- Rejection of invalid qubit counts, out-of-range indices and CNOT control = target

These are analytical reference tests. The results have not yet been compared
with an external simulator.

## Next Steps
- Minimal iOS integration of the C++ core (C++/Swift interoperability still to be decided)
- Runtime and memory benchmarks for 5, 10 and 15 qubits
- Final prototype, documentation and presentation
