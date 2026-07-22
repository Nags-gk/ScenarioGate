#include "scenariogate/json_writer.hpp"
#include <sstream>
#include <iomanip>

namespace scenariogate {

namespace {
std::string esc(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '"' || c == '\\') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}
} // namespace

std::string JsonWriter::write(const AggregateReport& report) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(4);
    os << "{\n";
    os << "  \"total_frames\": " << report.total_frames << ",\n";
    os << "  \"overall_precision\": " << report.overall_precision << ",\n";
    os << "  \"overall_recall\": " << report.overall_recall << ",\n";
    os << "  \"overall_false_positive_rate\": " << report.overall_false_positive_rate << ",\n";
    os << "  \"worst_min_ttc_s\": " << report.worst_min_ttc_s << ",\n";
    os << "  \"processing_time_ms\": " << report.processing_time_ms << ",\n";
    os << "  \"throughput_records_per_sec\": " << report.throughput_records_per_sec << ",\n";
    os << "  \"threads_used\": " << report.threads_used << ",\n";
    os << "  \"gate_passed\": " << (report.gate_passed ? "true" : "false") << ",\n";
    os << "  \"scenarios\": [\n";
    for (size_t i = 0; i < report.scenarios.size(); ++i) {
        const auto& s = report.scenarios[i];
        os << "    {\n";
        os << "      \"scenario_name\": \"" << esc(s.scenario_name) << "\",\n";
        os << "      \"frame_count\": " << s.frame_count << ",\n";
        os << "      \"precision\": " << s.precision << ",\n";
        os << "      \"recall\": " << s.recall << ",\n";
        os << "      \"false_positive_rate\": " << s.false_positive_rate << ",\n";
        os << "      \"min_ttc_s\": " << s.min_ttc_s << ",\n";
        os << "      \"mean_detection_latency_ms\": " << s.mean_detection_latency_ms << ",\n";
        os << "      \"safety_margin_violation\": " << (s.safety_margin_violation ? "true" : "false") << "\n";
        os << "    }" << (i + 1 < report.scenarios.size() ? "," : "") << "\n";
    }
    os << "  ]\n";
    os << "}\n";
    return os.str();
}

} // namespace scenariogate
