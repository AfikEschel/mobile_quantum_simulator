#pragma once

#include <complex>
#include <cstddef>
#include <string>
#include <vector>

// State-vector simulator for a small register of qubits.
//
// Bit convention (little-endian): qubit 0 is the least-significant bit of the
// basis index. Example with 2 qubits: index 1 = binary 01 = qubit 0 is |1>,
// qubit 1 is |0>. Labels are written with the most significant bit on the left.
class QuantumSimulator {
public:
    using Amplitude = std::complex<double>;

    // Conservative prototype limit: 2^20 amplitudes * 16 bytes = 16 MiB.
    static constexpr int kMaxQubits = 20;

    // Creates a register of numQubits qubits in state |00...0>.
    // Throws std::invalid_argument if numQubits is not in [1, kMaxQubits].
    explicit QuantumSimulator(int numQubits);

    int numQubits() const;
    const std::vector<Amplitude>& state() const;

    // Probability of each basis state: |amplitude|^2.
    std::vector<double> probabilities() const;

    // Basis state label, e.g. index 1 with 2 qubits -> "01".
    std::string basisLabel(std::size_t index) const;

    // Gates. Invalid qubit indices throw std::out_of_range;
    // cnot with control == target throws std::invalid_argument.
    void x(int qubit);
    void h(int qubit);
    void cnot(int control, int target);

private:
    void checkQubit(int qubit) const;

    int numQubits_;
    std::vector<Amplitude> amplitudes_;
};
