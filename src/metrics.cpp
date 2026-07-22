#include "scenariogate/metrics.hpp"
#include <cmath>
#include <limits>

namespace scenariogate {

namespace {

inline double distance(const Frame& f) {
    double dx = f.ego_x - f.obstacle_x;
    double dy = f.ego_y - f.obstacle_y;
    return std::sqrt(dx * dx + dy * dy);
}

} // namespace

ScenarioResult MetricsEngine::evaluate(const std::string& scenario_name,
                                        const std::vector<Frame>& frames) {
    ScenarioResult r;
    r.scenario_name = scenario_name;
    r.frame_count = frames.size();
    if (frames.empty()) return r;

    double min_ttc = std::numeric_limits<double>::max();
    bool found_closing_encounter = false;

    // --- Frame-level confusion counts + closing-distance TTC scan ---
    for (size_t i = 0; i < frames.size(); ++i) {
        const Frame& f = frames[i];

        if (f.detected && f.ground_truth) r.true_positive++;
        else if (f.detected && !f.ground_truth) r.false_positive++;
        else if (!f.detected && f.ground_truth) r.false_negative++;
        else r.true_negative++;

        if (i > 0) {
            const Frame& prev = frames[i - 1];
            double dt_s = (f.timestamp_ms - prev.timestamp_ms) / 1000.0;
            if (dt_s > 1e-6) {
                double d_now = distance(f);
                double d_prev = distance(prev);
                double closing_rate = (d_prev - d_now) / dt_s; // m/s, positive = closing
                if (closing_rate > 0.1 && d_now > 1e-3) {
                    double ttc = d_now / closing_rate;
                    if (ttc < min_ttc) {
                        min_ttc = ttc;
                        found_closing_encounter = true;
                    }
                }
            }
        }
    }
    r.min_ttc_s = found_closing_encounter ? min_ttc : -1.0;

    // --- Detection latency across rising-edge ground-truth events ---
    double latency_sum_ms = 0.0;
    int latency_events = 0;
    bool in_event = false;
    double event_onset_ms = 0.0;
    bool event_detected = false;
    double event_detect_ms = 0.0;

    auto close_event = [&]() {
        if (in_event && event_detected) {
            latency_sum_ms += (event_detect_ms - event_onset_ms);
            latency_events++;
        }
        in_event = false;
        event_detected = false;
    };

    for (const Frame& f : frames) {
        if (f.ground_truth && !in_event) {
            in_event = true;
            event_onset_ms = f.timestamp_ms;
            event_detected = false;
        }
        if (in_event && f.detected && !event_detected) {
            event_detected = true;
            event_detect_ms = f.timestamp_ms;
        }
        if (in_event && !f.ground_truth) {
            close_event();
        }
    }
    close_event(); // flush trailing event if log ends mid-event

    r.mean_detection_latency_ms = latency_events > 0
        ? (latency_sum_ms / latency_events)
        : -1.0;

    // --- Precision / Recall / FPR ---
    uint64_t tp = r.true_positive, fp = r.false_positive;
    uint64_t fn = r.false_negative, tn = r.true_negative;

    r.precision = (tp + fp) > 0 ? static_cast<double>(tp) / (tp + fp) : 1.0;
    r.recall    = (tp + fn) > 0 ? static_cast<double>(tp) / (tp + fn) : 1.0;
    r.false_positive_rate = (fp + tn) > 0
        ? static_cast<double>(fp) / (fp + tn) : 0.0;

    return r;
}

} // namespace scenariogate
