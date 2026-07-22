#include "scenariogate/gate.hpp"

namespace scenariogate {

void GateChecker::apply(AggregateReport& report, const GateConfig& cfg) {
    bool passed = true;

    for (auto& s : report.scenarios) {
        s.safety_margin_violation =
            (s.min_ttc_s >= 0.0 && s.min_ttc_s < cfg.min_ttc_s);
        if (s.safety_margin_violation) passed = false;
    }

    if (report.overall_false_positive_rate > cfg.max_false_positive_rate) passed = false;
    if (report.overall_recall < cfg.min_recall) passed = false;

    report.gate_passed = passed;
}

} // namespace scenariogate
