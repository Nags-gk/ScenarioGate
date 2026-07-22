#pragma once
#include "scenariogate/types.hpp"

namespace scenariogate {

struct GateConfig {
    double max_false_positive_rate = 0.02;  // reject build if overall FPR exceeds this
    double min_ttc_s = 1.5;                 // any scenario dipping below this trips a violation
    double min_recall = 0.95;               // minimum acceptable detection recall
};

// Applies threshold checks to a computed AggregateReport, marking
// per-scenario safety_margin_violation flags and setting gate_passed.
// Mirrors the CI/CD quality-gate pattern used in the author's Python/
// pytest validation pipelines, implemented natively in C++.
class GateChecker {
public:
    static void apply(AggregateReport& report, const GateConfig& cfg);
};

} // namespace scenariogate
