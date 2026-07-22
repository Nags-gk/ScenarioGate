#pragma once
#include <string>
#include "scenariogate/types.hpp"

namespace scenariogate {

// Serializes an AggregateReport to a JSON string. Hand-rolled and
// schema-specific (not a general-purpose serializer) since the report
// shape is small and fixed, and it keeps the tool dependency-free.
class JsonWriter {
public:
    static std::string write(const AggregateReport& report);
};

} // namespace scenariogate
