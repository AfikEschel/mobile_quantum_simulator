// Terminal demonstration: runs two fixed circuits and prints the
// basis-state probabilities computed by the simulation core.

#include "simulator.hpp"

#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

static void printProbabilities(const QuantumSimulator& sim) {
    const std::vector<double> probs = sim.probabilities();
    for (std::size_t i = 0; i < probs.size(); ++i) {
        std::cout << "  |" << sim.basisLabel(i) << ">  p = "
                  << std::fixed << std::setprecision(4) << probs[i] << "\n";
    }
    std::cout << "\n";
}

int main() {
    try {
        std::cout << "Mobile Quantum Simulator - terminal demo\n"
                  << "(qubit 0 is the rightmost bit in each label)\n\n";

        std::cout << "Circuit 1: one-qubit Hadamard\n"
                  << "  start |0>, apply H(0)\n";
        QuantumSimulator hadamard(1);
        hadamard.h(0);
        printProbabilities(hadamard);

        std::cout << "Circuit 2: two-qubit Bell state\n"
                  << "  start |00>, apply H(0), then CNOT(0,1)\n";
        QuantumSimulator bell(2);
        bell.h(0);
        bell.cnot(0, 1);
        printProbabilities(bell);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
