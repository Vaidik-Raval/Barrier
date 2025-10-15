#ifndef BARRIER_UTILS_REPORTGENERATOR_H
#define BARRIER_UTILS_REPORTGENERATOR_H

#include "Barrier/Analysis/HeuristicEngine.h"
#include "llvm/IR/Module.h"
#include <string>
#include <vector>

namespace barrier {
namespace utils {

/// Protection information for a function
struct ProtectionInfo {
    std::string FunctionName;
    std::vector<std::string> AppliedProtections;
    double ComplexityScore;
    double CentralityScore;
    bool IsHotspot;
};

/// Overall statistics
struct ProtectionStatistics {
    unsigned TotalFunctions;
    unsigned ProtectedFunctions;
    unsigned StringsEncrypted;
    unsigned HotspotsIdentified;
};

/// Report Generator
/// Generates detailed JSON reports of applied protections
class ReportGenerator {
public:
    ReportGenerator(const std::string &InputFile, const std::string &OutputFile);
    
    /// Add protection information
    void addProtectionInfo(const ProtectionInfo &Info);
    
    /// Set statistics
    void setStatistics(const ProtectionStatistics &Stats);
    
    /// Add heuristic analysis results
    void addAnalysisResults(const barrier::analysis::HeuristicEngine &Engine);
    
    /// Generate and write the JSON report
    bool generateReport(const std::string &OutputPath);
    
private:
    std::string InputFile;
    std::string OutputFile;
    std::vector<ProtectionInfo> Protections;
    ProtectionStatistics Statistics;
    
    std::string getCurrentTimestamp() const;
    std::string escapeJson(const std::string &S) const;
};

} // namespace utils
} // namespace barrier

#endif // BARRIER_UTILS_REPORTGENERATOR_H
