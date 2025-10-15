#include "Barrier/Passes/BogusCodeInsertion.h"
#include "Barrier/Utils/LLVMUtils.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Instructions.h"
#include "llvm/Transforms/Utils/BasicBlockUtils.h"
#include <random>

using namespace llvm;
using namespace barrier::passes;

PreservedAnalyses BogusCodeInsertionPass::run(Function &F, FunctionAnalysisManager &AM) {
    if (runOnFunction(F)) {
        return PreservedAnalyses::none();
    }
    return PreservedAnalyses::all();
}

bool BogusCodeInsertionPass::runOnFunction(Function &F) {
    if (!barrier::utils::shouldObfuscate(&F)) {
        return false;
    }
    
    insertBogusCode(F);
    return true;
}

void BogusCodeInsertionPass::insertBogusCode(Function &F) {
    LLVMContext &Context = F.getContext();
    std::vector<BasicBlock*> OriginalBlocks;
    
    // Collect original blocks
    for (BasicBlock &BB : F) {
        OriginalBlocks.push_back(&BB);
    }
    
    // Insert bogus code in each block
    for (BasicBlock *BB : OriginalBlocks) {
        // Find a suitable insertion point (not before PHI nodes)
        Instruction *InsertPoint = BB->getFirstNonPHI();
        if (!InsertPoint) continue;
        
        IRBuilder<> Builder(InsertPoint);
        
        // Create opaque predicate (always true but hard to analyze)
        Value *OpaquePred = barrier::utils::createOpaquePredicate(BB, true);
        
        // Create bogus basic blocks
        BasicBlock *BogusBB = BasicBlock::Create(Context, "bogus", &F);
        BasicBlock *RealBB = BB->splitBasicBlock(InsertPoint, "real");
        
        // Remove the unconditional branch created by splitBasicBlock
        BB->getTerminator()->eraseFromParent();
        
        // Add conditional branch based on opaque predicate
        Builder.SetInsertPoint(BB);
        Builder.CreateCondBr(OpaquePred, RealBB, BogusBB);
        
        // Fill bogus block with junk code
        IRBuilder<> BogusBuilder(BogusBB);
        
        // Create some bogus computations
        Value *BogusVal1 = BogusBuilder.CreateAdd(
            ConstantInt::get(Type::getInt32Ty(Context), 
                barrier::utils::getRandomValue(1, 100)),
            ConstantInt::get(Type::getInt32Ty(Context), 
                barrier::utils::getRandomValue(1, 100)),
            "bogus.add"
        );
        
        Value *BogusVal2 = BogusBuilder.CreateMul(
            BogusVal1,
            ConstantInt::get(Type::getInt32Ty(Context), 
                barrier::utils::getRandomValue(1, 10)),
            "bogus.mul"
        );
        
        Value *BogusVal3 = BogusBuilder.CreateXor(
            BogusVal2,
            ConstantInt::get(Type::getInt32Ty(Context), 
                barrier::utils::getRandomValue(1, 255)),
            "bogus.xor"
        );
        
        // Create a bogus alloca and store (will likely be optimized away but adds noise)
        AllocaInst *BogusAlloca = BogusBuilder.CreateAlloca(
            Type::getInt32Ty(Context), nullptr, "bogus.var");
        BogusBuilder.CreateStore(BogusVal3, BogusAlloca);
        
        // Bogus block should never execute, but we make it jump back to real path
        // to maintain CFG validity
        BogusBuilder.CreateBr(RealBB);
    }
}
