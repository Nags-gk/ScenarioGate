#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "scenariogate/csv_reader.hpp"
#include "scenariogate/gate.hpp"
#include "scenariogate/json_writer.hpp"
#include "scenariogate/metrics.hpp"
#include "scenariogate/thread_pool.hpp"
#include "scenariogate/types.hpp"

namespace fs = std::filesystem;
using namespace scenariogate;

namespace {

struct CliOptions {
    std::string input_dir;
    std::string output_path = "report.json";
    unsigned threads = std::thread::hardware_concurrency() > 0
        ? std::thread::hardware_concurrency() : 4;
    double max_fpr = 0.02;
    double min_ttc = 1.5;
    double min_recall = 0.95;
};

void print_usage(const char* prog) {
    std::cerr << "Usage: " << prog << " --input-dir <dir> [--output report.json] "
              << "[--threads N] [--max-fpr F] [--min-ttc S] [--min-recall R]\n";
}

bool parse_args(int argc, char** argv, CliOptions& opt) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) throw std::runtime_error("missing value for " + arg);
            return argv[++i];
        };
        if (arg == "--input-dir") opt.input_dir = next();
        else if (arg == "--output") opt.output_path = next();
        else if (arg == "--threads") opt.threads = static_cast<unsigned>(std::stoul(next()));
        else if (arg == "--max-fpr") opt.max_fpr = std::stod(next());
        else if (arg == "--min-ttc") opt.min_ttc = std::stod(next());
        else if (arg == "--min-recall") opt.min_recall = std::stod(next());
        else if (arg == "--help") { print_usage(argv[0]); return false; }
        else { std::cerr << "Unknown argument: " << arg << "\n"; return false; }
    }
    if (opt.input_dir.empty()) {
        print_usage(argv[0]);
        return false;
    }
    return true;
}

} // namespace

int main(int argc, char** argv) {
    CliOptions opt;
    if (!parse_args(argc, argv, opt)) return 2;

    std::vector<std::string> scenario_files;
    for (const auto& entry : fs::directory_iterator(opt.input_dir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".csv") {
            scenario_files.push_back(entry.path().string());
        }
    }
    if (scenario_files.empty()) {
        std::cerr << "No .csv scenario logs found in " << opt.input_dir << "\n";
        return 2;
    }

    AggregateReport report;
    report.threads_used = opt.threads;

    auto t_start = std::chrono::steady_clock::now();
    {
        ThreadPool pool(opt.threads);
        std::vector<std::future<ScenarioResult>> futures;
        futures.reserve(scenario_files.size());

        for (const auto& path : scenario_files) {
            futures.push_back(pool.submit([path]() -> ScenarioResult {
                auto frames = CsvLogReader::read(path);
                std::string name = fs::path(path).stem().string();
                return MetricsEngine::evaluate(name, frames);
            }));
        }

        for (auto& fut : futures) {
            ScenarioResult r = fut.get();
            report.total_frames += r.frame_count;
            report.total_true_positive += r.true_positive;
            report.total_false_positive += r.false_positive;
            report.total_false_negative += r.false_negative;
            report.total_true_negative += r.true_negative;
            if (r.min_ttc_s >= 0.0 &&
                (report.worst_min_ttc_s < 0.0 || r.min_ttc_s < report.worst_min_ttc_s)) {
                report.worst_min_ttc_s = r.min_ttc_s;
            }
            report.scenarios.push_back(std::move(r));
        }
    }
    auto t_end = std::chrono::steady_clock::now();

    double elapsed_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();
    report.processing_time_ms = elapsed_ms;
    report.throughput_records_per_sec =
        elapsed_ms > 0.0 ? (report.total_frames / (elapsed_ms / 1000.0)) : 0.0;

    uint64_t tp = report.total_true_positive, fp = report.total_false_positive;
    uint64_t fn = report.total_false_negative, tn = report.total_true_negative;
    report.overall_precision = (tp + fp) > 0 ? static_cast<double>(tp) / (tp + fp) : 1.0;
    report.overall_recall = (tp + fn) > 0 ? static_cast<double>(tp) / (tp + fn) : 1.0;
    report.overall_false_positive_rate = (fp + tn) > 0 ? static_cast<double>(fp) / (fp + tn) : 0.0;

    GateConfig gate_cfg{opt.max_fpr, opt.min_ttc, opt.min_recall};
    GateChecker::apply(report, gate_cfg);

    std::ofstream out(opt.output_path);
    out << JsonWriter::write(report);
    out.close();

    std::cout << "ScenarioGate: processed " << scenario_files.size() << " scenario logs, "
              << report.total_frames << " frames in " << elapsed_ms << " ms "
              << "(" << report.threads_used << " threads, "
              << static_cast<uint64_t>(report.throughput_records_per_sec) << " rec/s)\n";
    std::cout << "Overall precision=" << report.overall_precision
              << " recall=" << report.overall_recall
              << " FPR=" << report.overall_false_positive_rate
              << " worst_min_TTC=" << report.worst_min_ttc_s << "s\n";
    std::cout << "Gate: " << (report.gate_passed ? "PASSED" : "FAILED") << "\n";
    std::cout << "Report written to " << opt.output_path << "\n";

    return report.gate_passed ? 0 : 1;
}
