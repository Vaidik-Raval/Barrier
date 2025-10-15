#include "Barrier/Analysis/HeuristicEngine.h"
#include "llvm/IR/CFG.h"
#include "llvm/IR/Instructions.h"
#include "llvm/Analysis/CallGraph.h"
#include "llvm/Support/raw_ostream.h"
#include <algorithm>
#include <set>

using namespace llvm;
using namespace barrier::analysis;

HeuristicEngine::HeuristicEngine(Module &M, HotspotThreshold Threshold)
    : M(M), Threshold(Threshold) {}

void HeuristicEngine::analyze() {
    // Initialize profiles for all functions
    for (Function &F : M) {
        if (!F.isDeclaration() && !F.empty()) {
            ComplexityProfile Profile;
            Profile.F = &F;
            Profile.FunctionName = F.getName().str();
            Profiles[&F] = Profile;
        }
    }
    
    // Run analysis phases
    computeCyclomaticComplexity();
    computeCallGraphCentrality();
    detectSensitivePatterns();
    computeOverallScores();
    classifyHotspots();
}

void HeuristicEngine::computeCyclomaticComplexity() {
    for (auto &Entry : Profiles) {
        Function *F = Entry.first;
        Entry.second.CyclomaticComplexity = calculateCyclomatic(F);
    }
}

unsigned HeuristicEngine::calculateCyclomatic(Function *F) {
    // Cyclomatic Complexity = E - N + 2P
    // where E = edges, N = nodes, P = connected components (1 for single function)
    // Simplified: M = E - N + 2
    
    unsigned Edges = 0;
    unsigned Nodes = 0;
    
    for (BasicBlock &BB : *F) {
        Nodes++;
        // Count outgoing edges
        Edges += BB.getTerminator()->getNumSuccessors();
    }
    
    // Alternative simple formula: count decision points + 1
    unsigned DecisionPoints = 0;
    for (BasicBlock &BB : *F) {
        Instruction *Term = BB.getTerminator();
        if (isa<BranchInst>(Term) || isa<SwitchInst>(Term)) {
            DecisionPoints++;
        }
    }
    
    return DecisionPoints + 1;
}

void HeuristicEngine::computeCallGraphCentrality() {
    // Build call graph
    std::map<Function*, std::set<Function*>> CallersMap;
    std::map<Function*, std::set<Function*>> CalleesMap;
    
    for (Function &F : M) {
        if (F.isDeclaration()) continue;
        
        for (BasicBlock &BB : F) {
            for (Instruction &I : BB) {
                if (auto *Call = dyn_cast<CallInst>(&I)) {
                    Function *Callee = Call->getCalledFunction();
                    if (Callee && !Callee->isDeclaration()) {
                        CallersMap[Callee].insert(&F);
                        CalleesMap[&F].insert(Callee);
                    }
                }
            }
        }
    }
    
    // Calculate centrality score
    // Simple metric: (in-degree + out-degree) / total functions
    double TotalFunctions = static_cast<double>(Profiles.size());
    
    for (auto &Entry : Profiles) {
        Function *F = Entry.first;
        unsigned InDegree = CallersMap[F].size();
        unsigned OutDegree = CalleesMap[F].size();
        
        Entry.second.CallGraphCentrality = 
            static_cast<double>(InDegree + OutDegree) / (TotalFunctions * 2.0);
    }
}

void HeuristicEngine::detectSensitivePatterns() {
    for (auto &Entry : Profiles) {
        Function *F = Entry.first;
        Entry.second.HasSensitivePatterns = hasSensitivePattern(F);
    }
}

bool HeuristicEngine::hasSensitivePattern(Function *F) {
    // Check for sensitive patterns:
    // 1. Function name contains keywords
    // 2. Contains cryptographic constants
    // 3. Uses specific sensitive APIs
    
    std::string FName = F->getName().str();
    std::transform(FName.begin(), FName.end(), FName.begin(), ::tolower);
    
    // Keywords that indicate sensitive functions
    const std::vector<std::string> SensitiveKeywords = {
        "license", "auth", "validate", "verify", "decrypt", "encrypt",
        "password", "key", "token", "secret", "security", "check",
        "drm", "protection", "critical", "sensitive"
    };
    
    for (const auto &Keyword : SensitiveKeywords) {
        if (FName.find(Keyword) != std::string::npos) {
            return true;
        }
    }
    
    // Check for cryptographic constants (common magic numbers)
    for (BasicBlock &BB : *F) {
        for (Instruction &I : BB) {
            if (auto *CI = dyn_cast<ConstantInt>(&I)) {
                uint64_t Val = CI->getZExtValue();
                // Common crypto constants (simplified check)
                if (Val == 0x61C88647 || Val == 0x9E3779B9 || 
                    Val == 0x5A827999 || Val == 0x6ED9EBA1) {
                    return true;
                }
            }
        }
    }
    
    return false;
}

void HeuristicEngine::computeOverallScores() {
    // Normalize and combine metrics
    
    // Find max values for normalization
    unsigned MaxComplexity = 1;
    double MaxCentrality = 0.01;
    
    for (const auto &Entry : Profiles) {
        MaxComplexity = std::max(MaxComplexity, Entry.second.CyclomaticComplexity);
        MaxCentrality = std::max(MaxCentrality, Entry.second.CallGraphCentrality);
    }
    
    // Compute weighted overall score
    const double ComplexityWeight = 0.4;
    const double CentralityWeight = 0.4;
    const double SensitiveWeight = 0.2;
    
    for (auto &Entry : Profiles) {
        ComplexityProfile &Profile = Entry.second;
        
        double NormComplexity = static_cast<double>(Profile.CyclomaticComplexity) / MaxComplexity;
        double NormCentrality = Profile.CallGraphCentrality / MaxCentrality;
        double SensitiveScore = Profile.HasSensitivePatterns ? 1.0 : 0.0;
        
        Profile.OverallScore = 
            ComplexityWeight * NormComplexity +
            CentralityWeight * NormCentrality +
            SensitiveWeight * SensitiveScore;
    }
}

void HeuristicEngine::classifyHotspots() {
    double ThresholdValue = getThresholdValue();
    
    for (auto &Entry : Profiles) {
        Entry.second.IsHotspot = (Entry.second.OverallScore >= ThresholdValue);
    }
}

double HeuristicEngine::getThresholdValue() const {
    switch (Threshold) {
        case HotspotThreshold::Low:    return 0.3;
        case HotspotThreshold::Medium: return 0.5;
        case HotspotThreshold::High:   return 0.7;
        default:                       return 0.5;
    }
}

const ComplexityProfile* HeuristicEngine::getProfile(Function *F) const {
    auto It = Profiles.find(F);
    return (It != Profiles.end()) ? &It->second : nullptr;
}

std::vector<const ComplexityProfile*> HeuristicEngine::getHotspots() const {
    std::vector<const ComplexityProfile*> Hotspots;
    for (const auto &Entry : Profiles) {
        if (Entry.second.IsHotspot) {
            Hotspots.push_back(&Entry.second);
        }
    }
    return Hotspots;
}

HeuristicEngine::Statistics HeuristicEngine::getStatistics() const {
    Statistics Stats;
    Stats.TotalFunctions = Profiles.size();
    Stats.HotspotCount = 0;
    Stats.SensitiveFunctions = 0;
    
    double TotalComplexity = 0.0;
    
    for (const auto &Entry : Profiles) {
        const ComplexityProfile &Profile = Entry.second;
        
        if (Profile.IsHotspot) Stats.HotspotCount++;
        if (Profile.HasSensitivePatterns) Stats.SensitiveFunctions++;
        
        TotalComplexity += Profile.CyclomaticComplexity;
    }
    
    Stats.AverageComplexity = Stats.TotalFunctions > 0 
        ? TotalComplexity / Stats.TotalFunctions 
        : 0.0;
    
    return Stats;
}
