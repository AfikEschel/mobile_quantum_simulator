// Analytical reference tests for QuantumSimulator.
// Expected values are written out by hand (e.g. 1/sqrt(2)) and do not use the
// simulator's gate code. No external framework: each check prints PASS/FAIL and
// the program returns a nonzero exit code if any check fails.

#include "../src/simulator.hpp"

#include <cmath>
#include <complex>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using Complex = std::complex<double>;

static const double kTolerance = 1e-6;
static const double kInvSqrt2 = 1.0 / std::sqrt(2.0);

static int passed = 0;
static int failed = 0;

static void check(const std::string& name, bool ok) {
    std::cout << (ok ? "PASS  " : "FAIL  ") << name << "\n";
    if (ok) {
        ++passed;
    } else {
        ++failed;
    }
}

static bool stateEquals(const QuantumSimulator& sim, const std::vector<Complex>& expected) {
    const std::vector<Complex>& actual = sim.state();
    if (actual.size() != expected.size()) {
        return false;
    }
    for (std::size_t i = 0; i < actual.size(); ++i) {
        if (!std::isfinite(actual[i].real()) || !std::isfinite(actual[i].imag())) {
            return false;
        }
        if (std::abs(actual[i] - expected[i]) > kTolerance) {
            return false;
        }
    }
    return true;
}

static bool probabilitiesEqual(const QuantumSimulator& sim, const std::vector<double>& expected) {
    const std::vector<double> actual = sim.probabilities();
    if (actual.size() != expected.size()) {
        return false;
    }
    for (std::size_t i = 0; i < actual.size(); ++i) {
        if (!std::isfinite(actual[i]) || std::abs(actual[i] - expected[i]) > kTolerance) {
            return false;
        }
    }
    return true;
}

// Returns true only if action() throws exactly the expected exception type.
template <typename ExpectedException, typename Action>
static bool throwsException(Action action) {
    try {
        action();
    } catch (const ExpectedException&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

static void testInitialization() {
    QuantumSimulator sim(2);
    check("init: |00> has amplitude 1, others 0", stateEquals(sim, {1, 0, 0, 0}));
    check("init: probabilities [1, 0, 0, 0]", probabilitiesEqual(sim, {1, 0, 0, 0}));
}

static void testX() {
    QuantumSimulator sim(1);
    sim.x(0);
    check("X|0> = |1>", stateEquals(sim, {0, 1}));
    sim.x(0);
    check("X X|0> = |0>", stateEquals(sim, {1, 0}));
}

static void testHadamard() {
    QuantumSimulator fromZero(1);
    fromZero.h(0);
    check("H|0> = (+1/sqrt2, +1/sqrt2)", stateEquals(fromZero, {kInvSqrt2, kInvSqrt2}));
    check("H|0> probabilities [0.5, 0.5]", probabilitiesEqual(fromZero, {0.5, 0.5}));

    QuantumSimulator fromOne(1);
    fromOne.x(0);
    fromOne.h(0);
    check("H|1> = (+1/sqrt2, -1/sqrt2)", stateEquals(fromOne, {kInvSqrt2, -kInvSqrt2}));

    QuantumSimulator twice(1);
    twice.h(0);
    twice.h(0);
    check("H H|0> = |0> (interference)", stateEquals(twice, {1, 0}));
}

static void testIndexingAndCnot() {
    QuantumSimulator sim(2);
    sim.x(0);
    check("indexing: X(0)|00> = |01> (basis index 1)", stateEquals(sim, {0, 1, 0, 0}));
    check("indexing: basis index 1 is labeled \"01\"", sim.basisLabel(1) == "01");
    sim.cnot(0, 1);
    check("CNOT(0,1)|01> = |11> (basis index 3)", stateEquals(sim, {0, 0, 0, 1}));

    QuantumSimulator inactive(2);
    inactive.x(1);
    inactive.cnot(0, 1);
    check("CNOT(0,1)|10> = |10> (control inactive)", stateEquals(inactive, {0, 0, 1, 0}));

    QuantumSimulator reversed(2);
    reversed.x(1);
    reversed.cnot(1, 0);
    check("CNOT(1,0)|10> = |11> (reversed orientation)", stateEquals(reversed, {0, 0, 0, 1}));
}

static void testBell() {
    QuantumSimulator sim(2);
    sim.h(0);
    sim.cnot(0, 1);
    check("Bell: amplitudes (1/sqrt2, 0, 0, 1/sqrt2)",
          stateEquals(sim, {kInvSqrt2, 0, 0, kInvSqrt2}));
    check("Bell: probabilities [0.5, 0, 0, 0.5]", probabilitiesEqual(sim, {0.5, 0, 0, 0.5}));
}

static void testNormalization() {
    QuantumSimulator sim(3);
    sim.h(0);
    sim.cnot(0, 1);
    sim.h(2);
    sim.x(1);
    sim.cnot(2, 0);
    sim.h(1);

    double sum = 0.0;
    bool allFinite = true;
    for (double p : sim.probabilities()) {
        allFinite = allFinite && std::isfinite(p);
        sum += p;
    }
    check("normalization: probabilities sum to 1 after 6-gate circuit",
          allFinite && std::abs(sum - 1.0) <= kTolerance);
}

static void testInvalidInput() {
    check("reject 0 qubits", throwsException<std::invalid_argument>([] { QuantumSimulator s(0); }));
    check("reject -1 qubits", throwsException<std::invalid_argument>([] { QuantumSimulator s(-1); }));
    check("reject 21 qubits (above limit)",
          throwsException<std::invalid_argument>([] { QuantumSimulator s(21); }));
    check("reject 64 qubits (checked before shift)",
          throwsException<std::invalid_argument>([] { QuantumSimulator s(64); }));

    bool acceptsLimit = true;
    try {
        QuantumSimulator s(QuantumSimulator::kMaxQubits);
    } catch (...) {
        acceptsLimit = false;
    }
    check("accept 20 qubits (limit)", acceptsLimit);

    QuantumSimulator sim(2);
    check("reject X on qubit 2 of 2-qubit register",
          throwsException<std::out_of_range>([&] { sim.x(2); }));
    check("reject H on qubit -1", throwsException<std::out_of_range>([&] { sim.h(-1); }));
    check("reject CNOT with out-of-range target",
          throwsException<std::out_of_range>([&] { sim.cnot(0, 2); }));
    check("reject CNOT with out-of-range control",
          throwsException<std::out_of_range>([&] { sim.cnot(-1, 0); }));
    check("reject CNOT with control == target",
          throwsException<std::invalid_argument>([&] { sim.cnot(1, 1); }));
    check("state unchanged after rejected gates", stateEquals(sim, {1, 0, 0, 0}));
}

int main() {
    try {
        testInitialization();
        testX();
        testHadamard();
        testIndexingAndCnot();
        testBell();
        testNormalization();
        testInvalidInput();
    } catch (const std::exception& e) {
        std::cout << "FAIL  unexpected exception: " << e.what() << "\n";
        ++failed;
    }

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
