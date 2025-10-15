#include "Barrier/Passes/ControlFlowFlattening.h"
#include "Barrier/Utils/LLVMUtils.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Instructions.h"
#include "llvm/Transforms/Utils/BasicBlockUtils.h"
#include "llvm/Support/raw_ostream.h"
#include <vector>
#include <map>

using namespace llvm;
using namespace barrier::passes;

PreservedAnalyses ControlFlowFlatteningPass::run(Function &F, FunctionAnalysisManager &AM) {
    if (runOnFunction(F)) {
        return PreservedAnalyses::none();
    }
    return PreservedAnalyses::all();
}

bool ControlFlowFlatteningPass::runOnFunction(Function &F) {
    // Skip functions that shouldn't be obfuscated
    if (!barrier::utils::shouldObfuscate(&F)) {
        return false;
    }
    
    return flatten(F);
}

bool ControlFlowFlatteningPass::flatten(Function &F) {
    // Get all basic blocks except entry and exit
    std::vector<BasicBlock*> OriginalBlocks = barrier::utils::getObfuscatableBlocks(F);
    
    if (OriginalBlocks.size() < 2) {
        // Not enough blocks to flatten
        return false;
    }
    
    BasicBlock *Entry = &F.getEntryBlock();
    LLVMContext &Context = F.getContext();
    
    // Create the dispatcher block
    BasicBlock *Dispatcher = BasicBlock::Create(Context, "dispatcher", &F, Entry->getNextNode());
    
    // Create switch variable (state variable)
    IRBuilder<> EntryBuilder(Entry->getTerminator());
    AllocaInst *SwitchVar = EntryBuilder.CreateAlloca(
        Type::getInt32Ty(Context), nullptr, "switch.var");
    
    // Initialize switch variable
    EntryBuilder.CreateStore(ConstantInt::get(Type::getInt32Ty(Context), 0), SwitchVar);
    
    // Replace entry terminator to jump to dispatcher
    Entry->getTerminator()->eraseFromParent();
    IRBuilder<> EntryTerm(Entry);
    EntryTerm.CreateBr(Dispatcher);
    
    // Create the switch instruction in dispatcher
    IRBuilder<> DispatcherBuilder(Dispatcher);
    LoadInst *SwitchValue = DispatcherBuilder.CreateLoad(
        Type::getInt32Ty(Context), SwitchVar, "switch.load");
    
    // Default case: infinite loop (should never reach)
    BasicBlock *DefaultBB = BasicBlock::Create(Context, "default.case", &F);
    IRBuilder<> DefaultBuilder(DefaultBB);
    DefaultBuilder.CreateBr(Dispatcher); // Loop back
    
    SwitchInst *Switch = DispatcherBuilder.CreateSwitch(SwitchValue, DefaultBB, OriginalBlocks.size());
    
    // Map each block to a case number
    std::map<BasicBlock*, unsigned> BlockToCase;
    for (size_t i = 0; i < OriginalBlocks.size(); i++) {
        BlockToCase[OriginalBlocks[i]] = i;
        Switch->addCase(ConstantInt::get(Type::getInt32Ty(Context), i), OriginalBlocks[i]);
    }
    
    // Modify all original blocks to update switch variable and jump back to dispatcher
    for (BasicBlock *BB : OriginalBlocks) {
        Instruction *Terminator = BB->getTerminator();
        
        if (auto *Br = dyn_cast<BranchInst>(Terminator)) {
            IRBuilder<> Builder(Terminator);
            
            if (Br->isUnconditional()) {
                // Unconditional branch: set next case and jump to dispatcher
                BasicBlock *Successor = Br->getSuccessor(0);
                
                if (BlockToCase.find(Successor) != BlockToCase.end()) {
                    unsigned NextCase = BlockToCase[Successor];
                    Builder.CreateStore(
                        ConstantInt::get(Type::getInt32Ty(Context), NextCase), 
                        SwitchVar);
                    Br->eraseFromParent();
                    Builder.CreateBr(Dispatcher);
                } else {
                    // Return or exit block - leave as is
                }
            } else {
                // Conditional branch
                Value *Condition = Br->getCondition();
                BasicBlock *TrueBB = Br->getSuccessor(0);
                BasicBlock *FalseBB = Br->getSuccessor(1);
                
                bool TrueIsInternal = BlockToCase.find(TrueBB) != BlockToCase.end();
                bool FalseIsInternal = BlockToCase.find(FalseBB) != BlockToCase.end();
                
                if (TrueIsInternal && FalseIsInternal) {
                    unsigned TrueCase = BlockToCase[TrueBB];
                    unsigned FalseCase = BlockToCase[FalseBB];
                    
                    Value *NextCase = Builder.CreateSelect(
                        Condition,
                        ConstantInt::get(Type::getInt32Ty(Context), TrueCase),
                        ConstantInt::get(Type::getInt32Ty(Context), FalseCase)
                    );
                    
                    Builder.CreateStore(NextCase, SwitchVar);
                    Br->eraseFromParent();
                    Builder.CreateBr(Dispatcher);
                }
                // If not both internal, leave as is (return paths)
            }
        } else if (isa<ReturnInst>(Terminator)) {
            // Leave return instructions as is
        } else if (auto *Switch = dyn_cast<SwitchInst>(Terminator)) {
            // Handle switch statements (simplified - just handle default)
            // In production, would map all cases
        }
    }
    
    return true;
}
