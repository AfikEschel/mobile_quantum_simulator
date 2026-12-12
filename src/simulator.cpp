#include "simulator.hpp"

#include <cmath>
#include <stdexcept>
#include <utility>

QuantumSimulator::QuantumSimulator(int numQubits) : numQubits_(numQubits) {
    // Check before shifting/allocating so large values cannot overflow.
    if (numQubits < 1 || numQubits > kMaxQubits) {
        throw std::invalid_argument("qubit count must be between 1 and " +
                                    std::to_string(kMaxQubits));
    }
    amplitudes_.assign(std::size_t{1} << numQubits, Amplitude(0.0, 0.0));
    amplitudes_[0] = Amplitude(1.0, 0.0);
}

int QuantumSimulator::numQubits() const {
    return numQubits_;
}

const std::vector<QuantumSimulator::Amplitude>& QuantumSimulator::state() const {
    return amplitudes_;
}

std::vector<double> QuantumSimulator::probabilities() const {
    std::vector<double> result(amplitudes_.size());
    for (std::size_t i = 0; i < amplitudes_.size(); ++i) {
        result[i] = std::norm(amplitudes_[i]);  // real^2 + imag^2
    }
    return result;
}

std::string QuantumSimulator::basisLabel(std::size_t index) const {
    if (index >= amplitudes_.size()) {
        throw std::out_of_range("basis index out of range");
    }
    std::string label(numQubits_, '0');
    for (int q = 0; q < numQubits_; ++q) {
        if (index & (std::size_t{1} << q)) {
            label[numQubits_ - 1 - q] = '1';  // qubit 0 is the rightmost character
        }
    }
    return label;
}

void QuantumSimulator::checkQubit(int qubit) const {
    if (qubit < 0 || qubit >= numQubits_) {
        throw std::out_of_range("qubit index " + std::to_string(qubit) +
                                " out of range for " + std::to_string(numQubits_) +
                                "-qubit register");
    }
}

// All gates visit each index i whose target bit is 0 exactly once and update
// it together with its partner i | mask (same index with the target bit set).
// This way every amplitude pair is processed exactly once, in place.

void QuantumSimulator::x(int qubit) {
    checkQubit(qubit);
    const std::size_t mask = std::size_t{1} << qubit;
    for (std::size_t i = 0; i < amplitudes_.size(); ++i) {
        if ((i & mask) == 0) {
            std::swap(amplitudes_[i], amplitudes_[i | mask]);
        }
    }
}

void QuantumSimulator::h(int qubit) {
    checkQubit(qubit);
    const std::size_t mask = std::size_t{1} << qubit;
    const double s = 1.0 / std::sqrt(2.0);
    for (std::size_t i = 0; i < amplitudes_.size(); ++i) {
        if ((i & mask) == 0) {
            const Amplitude a0 = amplitudes_[i];
            const Amplitude a1 = amplitudes_[i | mask];
            amplitudes_[i] = s * (a0 + a1);
            amplitudes_[i | mask] = s * (a0 - a1);
        }
    }
}

void QuantumSimulator::cnot(int control, int target) {
    checkQubit(control);
    checkQubit(target);
    if (control == target) {
        throw std::invalid_argument("CNOT control and target must differ");
    }
    const std::size_t controlMask = std::size_t{1} << control;
    const std::size_t targetMask = std::size_t{1} << target;
    for (std::size_t i = 0; i < amplitudes_.size(); ++i) {
        if ((i & controlMask) != 0 && (i & targetMask) == 0) {
            std::swap(amplitudes_[i], amplitudes_[i | targetMask]);
        }
    }
}
