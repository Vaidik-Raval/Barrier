#include "Barrier/Analysis/HeuristicEngine.h"
#include "Barrier/Passes/ControlFlowFlattening.h"
#include "Barrier/Passes/BogusCodeInsertion.h"
#include "Barrier/Passes/StringEncryption.h"
#include "Barrier/Utils/ReportGenerator.h"

#include "llvm/IR/Module.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/PassManager.h"
#include "llvm/IRReader/IRReader.h"
#include "llvm/Bitcode/BitcodeWriter.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/SourceMgr.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Passes/PassBuilder.h"

#include <memory>
#include <string>

using namespace llvm;
using namespace barrier;

// Command line options
static cl::opt<std::string> InputFilename(cl::Positional,
    cl::desc("<input bitcode file>"),
    cl::Required);

static cl::opt<std::string> OutputFilename("o",
    cl::desc("Output file"),
    cl::value_desc("filename"),
    cl::Required);

static cl::opt<bool> EnableCFF("control-flow-flattening",
    cl::desc("Enable Control Flow Flattening"),
    cl::init(false));

static cl::opt<bool> EnableBogus("bogus-code-insertion",
    cl::desc("Enable Bogus Code Insertion"),
    cl::init(false));

static cl::opt<bool> EnableStringEnc("string-encryption",
    cl::desc("Enable String Encryption"),
    cl::init(false));

static cl::opt<bool> EnableAll("all-protections",
    cl::desc("Enable all protection techniques"),
    cl::init(false));

static cl::opt<std::string> HotspotThresholdStr("hotspot-threshold",
    cl::desc("Hotspot detection threshold (low, medium, high)"),
    cl::init("medium"),
    cl::value_desc("threshold"));

static cl::opt<std::string> ReportFile("report",
    cl::desc("Generate JSON report"),
    cl::value_desc("filename"),
    cl::init(""));

static cl::opt<bool> Verbose("verbose",
    cl::desc("Enable verbose output"),
    cl::init(false));

// Parse threshold string
analysis::HotspotThreshold parseThreshold(const std::string &Str) {
    if (Str == "low") return analysis::HotspotThreshold::Low;
    if (Str == "high") return analysis::HotspotThreshold::High;
    return analysis::HotspotThreshold::Medium;
}

int main(int argc, char **argv) {
    // Parse command line options
    cl::ParseCommandLineOptions(argc, argv, "Barrier - Intelligent Software Protection\n");
    
    // Initialize LLVM
    LLVMContext Context;
    SMDiagnostic Err;
    
    // Load input module
    if (Verbose) {
        outs() << "Loading input file: " << InputFilename << "\n";
    }
    
    std::unique_ptr<Module> M = parseIRFile(InputFilename, Err, Context);
    if (!M) {
        Err.print(argv[0], errs());
        return 1;
    }
    
    if (Verbose) {
        outs() << "Module loaded successfully\n";
        outs() << "Functions: " << M->getFunctionList().size() << "\n";
    }
    
    // Determine which protections to apply
    bool ApplyCFF = EnableCFF || EnableAll;
    bool ApplyBogus = EnableBogus || EnableAll;
    bool ApplyStringEnc = EnableStringEnc || EnableAll;
    
    if (!ApplyCFF && !ApplyBogus && !ApplyStringEnc) {
        errs() << "Warning: No protection techniques enabled. Use --all-protections or specific flags.\n";
        ApplyCFF = ApplyBogus = ApplyStringEnc = true; // Default to all
    }
    
    // Phase 1: Heuristic Analysis
    if (Verbose) {
        outs() << "\n=== Phase 1: Heuristic Analysis ===\n";
    }
    
    analysis::HotspotThreshold Threshold = parseThreshold(HotspotThresholdStr);
    analysis::HeuristicEngine Engine(*M, Threshold);
    Engine.analyze();
    
    auto Stats = Engine.getStatistics();
    if (Verbose) {
        outs() << "Total functions analyzed: " << Stats.TotalFunctions << "\n";
        outs() << "Hotspots identified: " << Stats.HotspotCount << "\n";
        outs() << "Average complexity: " << Stats.AverageComplexity << "\n";
        outs() << "Sensitive functions: " << Stats.SensitiveFunctions << "\n";
    }
    
    // Phase 2: Apply Obfuscation Passes
    if (Verbose) {
        outs() << "\n=== Phase 2: Applying Protections ===\n";
    }
    
    // Create pass managers
    ModulePassManager MPM;
    FunctionPassManager FPM;
    
    // Add string encryption (module pass)
    if (ApplyStringEnc) {
        if (Verbose) outs() << "Enabling String Encryption\n";
        MPM.addPass(passes::StringEncryptionPass());
    }
    
    // Create module-to-function adaptor for function passes
    if (ApplyCFF || ApplyBogus) {
        // Apply passes based on heuristic analysis
        for (Function &F : *M) {
            if (F.isDeclaration() || F.empty()) continue;
            
            const analysis::ComplexityProfile *Profile = Engine.getProfile(&F);
            if (!Profile) continue;
            
            FunctionAnalysisManager FAM;
            
            if (Profile->IsHotspot) {
                // Apply strong protections to hotspots
                if (ApplyCFF) {
                    if (Verbose) {
                        outs() << "Applying Control Flow Flattening to hotspot: " 
                               << F.getName() << "\n";
                    }
                    passes::ControlFlowFlatteningPass CFFPass;
                    CFFPass.run(F, FAM);
                }
                
                if (ApplyBogus) {
                    if (Verbose) {
                        outs() << "Applying Bogus Code Insertion to hotspot: " 
                               << F.getName() << "\n";
                    }
                    passes::BogusCodeInsertionPass BogusPass;
                    BogusPass.run(F, FAM);
                }
            } else {
                // Apply lighter protections to standard functions
                if (ApplyBogus) {
                    if (Verbose) {
                        outs() << "Applying Bogus Code Insertion to: " 
                               << F.getName() << "\n";
                    }
                    passes::BogusCodeInsertionPass BogusPass;
                    BogusPass.run(F, FAM);
                }
            }
        }
    }
    
    // Run module passes
    ModuleAnalysisManager MAM;
    MPM.run(*M, MAM);
    
    // Phase 3: Generate Report
    if (!ReportFile.empty()) {
        if (Verbose) {
            outs() << "\n=== Phase 3: Generating Report ===\n";
        }
        
        utils::ReportGenerator Reporter(InputFilename, OutputFilename);
        Reporter.addAnalysisResults(Engine);
        
        utils::ProtectionStatistics ReportStats;
        ReportStats.TotalFunctions = Stats.TotalFunctions;
        ReportStats.HotspotsIdentified = Stats.HotspotCount;
        ReportStats.ProtectedFunctions = Stats.HotspotCount; // Simplified
        ReportStats.StringsEncrypted = ApplyStringEnc ? 1 : 0; // Simplified
        
        Reporter.setStatistics(ReportStats);
        
        if (Reporter.generateReport(ReportFile)) {
            if (Verbose) {
                outs() << "Report generated: " << ReportFile << "\n";
            }
        } else {
            errs() << "Error: Failed to generate report\n";
        }
    }
    
    // Write output
    if (Verbose) {
        outs() << "\n=== Writing Protected Binary ===\n";
        outs() << "Output file: " << OutputFilename << "\n";
    }
    
    std::error_code EC;
    raw_fd_ostream Out(OutputFilename, EC, sys::fs::OF_None);
    
    if (EC) {
        errs() << "Error opening output file: " << EC.message() << "\n";
        return 1;
    }
    
    WriteBitcodeToFile(*M, Out);
    Out.flush();
    
    if (Verbose) {
        outs() << "\n=== Protection Complete ===\n";
    }
    
    outs() << "Successfully protected: " << OutputFilename << "\n";
    outs() << "Hotspots protected: " << Stats.HotspotCount << "\n";
    outs() << "Total functions: " << Stats.TotalFunctions << "\n";
    
    return 0;
}
