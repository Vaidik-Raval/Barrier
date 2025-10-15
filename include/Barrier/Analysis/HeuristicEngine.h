#ifndef BARRIER_ANALYSIS_HEURISTICENGINE_H
#define BARRIER_ANALYSIS_HEURISTICENGINE_H

#include "llvm/IR/Module.h"
#include "llvm/IR/Function.h"
#include <map>
#include <string>
#include <vector>

namespace barrier {
namespace analysis {

/// Represents a function's complexity profile
struct ComplexityProfile {
    llvm::Function *F;
    std::string FunctionName;
    
    // Metrics
    unsigned CyclomaticComplexity;
    double CallGraphCentrality;
    bool HasSensitivePatterns;
    
    // Combined score (0.0 - 1.0)
    double OverallScore;
    
    // Classification
    bool IsHotspot;
    
    ComplexityProfile() 
        : F(nullptr), CyclomaticComplexity(0), 
          CallGraphCentrality(0.0), HasSensitivePatterns(false),
          OverallScore(0.0), IsHotspot(false) {}
};

/// Threshold levels for hotspot detection
enum class HotspotThreshold {
    Low,      // More functions classified as hotspots
    Medium,   // Balanced approach
    High      // Only most critical functions
};

/// The Intelligent Heuristic Engine
/// Performs static analysis to identify code hotspots
class HeuristicEngine {
public:
    HeuristicEngine(llvm::Module &M, HotspotThreshold Threshold = HotspotThreshold::Medium);
    
    /// Run the complete analysis pipeline
    void analyze();
    
    /// Get the complexity profile for a specific function
    const ComplexityProfile* getProfile(llvm::Function *F) const;
    
    /// Get all identified hotspots
    std::vector<const ComplexityProfile*> getHotspots() const;
    
    /// Get all profiles
    const std::map<llvm::Function*, ComplexityProfile>& getAllProfiles() const {
        return Profiles;
    }
    
    /// Get statistics
    struct Statistics {
        unsigned TotalFunctions;
        unsigned HotspotCount;
        double AverageComplexity;
        unsigned SensitiveFunctions;
    };
    Statistics getStatistics() const;
    
private:
    llvm::Module &M;
    HotspotThreshold Threshold;
    std::map<llvm::Function*, ComplexityProfile> Profiles;
    
    /// Analysis phases
    void computeCyclomaticComplexity();
    void computeCallGraphCentrality();
    void detectSensitivePatterns();
    void computeOverallScores();
    void classifyHotspots();
    
    /// Helper functions
    unsigned calculateCyclomatic(llvm::Function *F);
    double calculateCentrality(llvm::Function *F);
    bool hasSensitivePattern(llvm::Function *F);
    double getThresholdValue() const;
};

} // namespace analysis
} // namespace barrier

#endif // BARRIER_ANALYSIS_HEURISTICENGINE_H
