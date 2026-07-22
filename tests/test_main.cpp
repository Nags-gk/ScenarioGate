#include "micro_test.hpp"
#include "scenariogate/csv_reader.hpp"
#include "scenariogate/gate.hpp"
#include "scenariogate/metrics.hpp"
#include <fstream>
#include <cstdio>

using namespace scenariogate;

namespace {

std::string write_temp_csv(const std::string& contents) {
    std::string path = "/tmp/scenariogate_test_XXXXXX.csv";
    // simple unique-ish name without mkstemp dependency on a specific header layout
    static int counter = 0;
    path = "/tmp/scenariogate_test_" + std::to_string(counter++) + ".csv";
    std::ofstream out(path);
    out << contents;
    out.close();
    return path;
}

} // namespace

TEST(csv_reader_parses_basic_rows) {
    std::string path = write_temp_csv(
        "frame_id,timestamp_ms,ego_x,ego_y,ego_speed_mps,obstacle_x,obstacle_y,obstacle_speed_mps,detected,ground_truth\n"
        "0,0,0,0,10,50,0,5,0,0\n"
        "1,100,1,0,10,49,0,5,1,1\n"
    );
    auto frames = CsvLogReader::read(path);
    CHECK(frames.size() == 2);
    CHECK(frames[0].frame_id == 0);
    CHECK(frames[1].detected == true);
    CHECK(frames[1].ground_truth == true);
    std::remove(path.c_str());
}

TEST(csv_reader_throws_on_malformed_row) {
    std::string path = write_temp_csv(
        "frame_id,timestamp_ms,ego_x,ego_y,ego_speed_mps,obstacle_x,obstacle_y,obstacle_speed_mps,detected,ground_truth\n"
        "0,0,0,0,10,50,0,5,0\n" // missing one column
    );
    bool threw = false;
    try {
        CsvLogReader::read(path);
    } catch (const std::exception&) {
        threw = true;
    }
    CHECK(threw);
    std::remove(path.c_str());
}

TEST(metrics_perfect_detection_yields_precision_recall_one) {
    std::vector<Frame> frames = {
        {0, 0,   0,0,10, 50,0,5, 1,1},
        {1, 100, 1,0,10, 49,0,5, 1,1},
        {2, 200, 2,0,10, 48,0,5, 0,0},
    };
    auto r = MetricsEngine::evaluate("perfect", frames);
    CHECK_NEAR(r.precision, 1.0, 1e-9);
    CHECK_NEAR(r.recall, 1.0, 1e-9);
    CHECK_NEAR(r.false_positive_rate, 0.0, 1e-9);
}

TEST(metrics_detects_false_positive) {
    std::vector<Frame> frames = {
        {0, 0,   0,0,10, 50,0,5, 1,0}, // detected but no ground truth => FP
        {1, 100, 1,0,10, 49,0,5, 0,0},
    };
    auto r = MetricsEngine::evaluate("fp_case", frames);
    CHECK(r.false_positive == 1);
    CHECK(r.true_negative == 1);
    CHECK_NEAR(r.false_positive_rate, 0.5, 1e-9);
}

TEST(metrics_ttc_shrinks_as_obstacle_closes) {
    // Ego stationary at origin, obstacle closing from 50m to 40m over 1s.
    std::vector<Frame> frames = {
        {0, 0,    0,0,0, 50,0,10, 0,0},
        {1, 1000, 0,0,0, 40,0,10, 0,0},
    };
    auto r = MetricsEngine::evaluate("closing", frames);
    CHECK(r.min_ttc_s > 0.0);
    // distance=40, closing_rate=(50-40)/1s=10 m/s => ttc = 4.0s
    CHECK_NEAR(r.min_ttc_s, 4.0, 1e-6);
}

TEST(metrics_detection_latency_measured_from_event_onset) {
    std::vector<Frame> frames = {
        {0, 0,    0,0,0, 50,0,0, 0,1}, // ground truth onset, not yet detected
        {1, 150,  0,0,0, 50,0,0, 0,1}, // still not detected
        {2, 300,  0,0,0, 50,0,0, 1,1}, // detected 300ms after onset
        {3, 450,  0,0,0, 50,0,0, 0,0}, // event ends
    };
    auto r = MetricsEngine::evaluate("latency_case", frames);
    CHECK_NEAR(r.mean_detection_latency_ms, 300.0, 1e-6);
}

TEST(gate_flags_ttc_violation_below_threshold) {
    AggregateReport report;
    ScenarioResult s;
    s.scenario_name = "tight_cutin";
    s.min_ttc_s = 0.8; // below default 1.5s threshold
    s.frame_count = 10;
    report.scenarios.push_back(s);
    report.overall_false_positive_rate = 0.0;
    report.overall_recall = 1.0;

    GateConfig cfg; // defaults: min_ttc_s = 1.5
    GateChecker::apply(report, cfg);

    CHECK(report.scenarios[0].safety_margin_violation == true);
    CHECK(report.gate_passed == false);
}

TEST(gate_passes_when_all_thresholds_satisfied) {
    AggregateReport report;
    ScenarioResult s;
    s.scenario_name = "clear_highway";
    s.min_ttc_s = 5.0;
    report.scenarios.push_back(s);
    report.overall_false_positive_rate = 0.001;
    report.overall_recall = 0.99;

    GateConfig cfg;
    GateChecker::apply(report, cfg);

    CHECK(report.scenarios[0].safety_margin_violation == false);
    CHECK(report.gate_passed == true);
}

int main() {
    return micro_test::run_all();
}
