#include "Barrier/Utils/ReportGenerator.h"
#include "llvm/Support/raw_ostream.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>

using namespace barrier::utils;

ReportGenerator::ReportGenerator(const std::string &InputFile, const std::string &OutputFile)
    : InputFile(InputFile), OutputFile(OutputFile) {
    Statistics.TotalFunctions = 0;
    Statistics.ProtectedFunctions = 0;
    Statistics.StringsEncrypted = 0;
    Statistics.HotspotsIdentified = 0;
}

void ReportGenerator::addProtectionInfo(const ProtectionInfo &Info) {
    Protections.push_back(Info);
}

void ReportGenerator::setStatistics(const ProtectionStatistics &Stats) {
    Statistics = Stats;
}

void ReportGenerator::addAnalysisResults(const barrier::analysis::HeuristicEngine &Engine) {
    auto AllProfiles = Engine.getAllProfiles();
    
    for (const auto &Entry : AllProfiles) {
        const auto &Profile = Entry.second;
        
        if (Profile.IsHotspot) {
            ProtectionInfo Info;
            Info.FunctionName = Profile.FunctionName;
            Info.ComplexityScore = Profile.CyclomaticComplexity;
            Info.CentralityScore = Profile.CallGraphCentrality;
            Info.IsHotspot = true;
            
            // Hotspots get strong protections
            Info.AppliedProtections.push_back("ControlFlowFlattening");
            Info.AppliedProtections.push_back("BogusCodeInsertion");
            
            Protections.push_back(Info);
        }
    }
    
    // Update statistics
    auto Stats = Engine.getStatistics();
    Statistics.HotspotsIdentified = Stats.HotspotCount;
}

bool ReportGenerator::generateReport(const std::string &OutputPath) {
    std::ofstream OutFile(OutputPath);
    if (!OutFile.is_open()) {
        llvm::errs() << "Error: Could not open report file: " << OutputPath << "\n";
        return false;
    }
    
    // Generate JSON report
    OutFile << "{\n";
    OutFile << "  \"version\": \"1.0.0\",\n";
    OutFile << "  \"timestamp\": \"" << getCurrentTimestamp() << "\",\n";
    OutFile << "  \"input_file\": \"" << escapeJson(InputFile) << "\",\n";
    OutFile << "  \"output_file\": \"" << escapeJson(OutputFile) << "\",\n";
    
    // Hotspots section
    OutFile << "  \"hotspots\": [\n";
    bool First = true;
    for (const auto &Info : Protections) {
        if (!Info.IsHotspot) continue;
        
        if (!First) OutFile << ",\n";
        First = false;
        
        OutFile << "    {\n";
        OutFile << "      \"function\": \"" << escapeJson(Info.FunctionName) << "\",\n";
        OutFile << "      \"complexity_score\": " << Info.ComplexityScore << ",\n";
        OutFile << "      \"centrality_score\": " << std::fixed << std::setprecision(2) 
                << Info.CentralityScore << ",\n";
        OutFile << "      \"protections\": [";
        
        for (size_t i = 0; i < Info.AppliedProtections.size(); i++) {
            if (i > 0) OutFile << ", ";
            OutFile << "\"" << Info.AppliedProtections[i] << "\"";
        }
        
        OutFile << "]\n";
        OutFile << "    }";
    }
    OutFile << "\n  ],\n";
    
    // Statistics section
    OutFile << "  \"statistics\": {\n";
    OutFile << "    \"total_functions\": " << Statistics.TotalFunctions << ",\n";
    OutFile << "    \"protected_functions\": " << Statistics.ProtectedFunctions << ",\n";
    OutFile << "    \"strings_encrypted\": " << Statistics.StringsEncrypted << ",\n";
    OutFile << "    \"hotspots_identified\": " << Statistics.HotspotsIdentified << "\n";
    OutFile << "  }\n";
    
    OutFile << "}\n";
    
    OutFile.close();
    return true;
}

std::string ReportGenerator::getCurrentTimestamp() const {
    auto Now = std::chrono::system_clock::now();
    auto Time = std::chrono::system_clock::to_time_t(Now);
    
    std::stringstream SS;
    SS << std::put_time(std::gmtime(&Time), "%Y-%m-%dT%H:%M:%SZ");
    return SS.str();
}

std::string ReportGenerator::escapeJson(const std::string &S) const {
    std::string Result;
    for (char C : S) {
        switch (C) {
            case '"':  Result += "\\\""; break;
            case '\\': Result += "\\\\"; break;
            case '\n': Result += "\\n"; break;
            case '\r': Result += "\\r"; break;
            case '\t': Result += "\\t"; break;
            default:   Result += C; break;
        }
    }
    return Result;
}
