#ifndef BARRIER_PASSES_CONTROLFLOWFLATTENING_H
#define BARRIER_PASSES_CONTROLFLOWFLATTENING_H

#include "llvm/IR/PassManager.h"
#include "llvm/Pass.h"

namespace barrier {
namespace passes {

/// Control Flow Flattening Pass
/// Transforms function control flow into a state machine
class ControlFlowFlatteningPass : public llvm::PassInfoMixin<ControlFlowFlatteningPass> {
public:
    llvm::PreservedAnalyses run(llvm::Function &F, llvm::FunctionAnalysisManager &AM);
    
    static bool isRequired() { return true; }
    
private:
    bool runOnFunction(llvm::Function &F);
    bool flatten(llvm::Function &F);
};

} // namespace passes
} // namespace barrier

#endif // BARRIER_PASSES_CONTROLFLOWFLATTENING_H
