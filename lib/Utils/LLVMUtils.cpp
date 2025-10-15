#include "Barrier/Utils/LLVMUtils.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/Transforms/Utils/Cloning.h"
#include <random>

using namespace llvm;
using namespace barrier::utils;

bool barrier::utils::shouldObfuscate(Function *F) {
    // Don't obfuscate:
    // - Declarations (no body)
    // - Intrinsics
    // - Very small functions (< 2 basic blocks)
    // - Functions with special attributes
    
    if (!F || F->isDeclaration()) {
        return false;
    }
    
    if (F->isIntrinsic()) {
        return false;
    }
    
    if (F->size() < 2) {
        return false;
    }
    
    // Skip functions with specific names (runtime functions, etc.)
    StringRef Name = F->getName();
    if (Name.startswith("llvm.") || 
        Name.startswith("__barrier_") ||
        Name.startswith("__cxx") ||
        Name.equals("main")) {
        return false;
    }
    
    return true;
}

std::vector<BasicBlock*> barrier::utils::getObfuscatableBlocks(Function &F) {
    std::vector<BasicBlock*> Blocks;
    
    for (BasicBlock &BB : F) {
        // Skip entry block (we'll handle it specially)
        if (&BB == &F.getEntryBlock()) {
            continue;
        }
        
        // Skip blocks that only contain return
        if (BB.size() == 1 && isa<ReturnInst>(BB.getTerminator())) {
            continue;
        }
        
        Blocks.push_back(&BB);
    }
    
    return Blocks;
}

Value* barrier::utils::createOpaquePredicate(BasicBlock *BB, bool AlwaysTrue) {
    // Create an opaque predicate: a condition that always evaluates to true/false
    // but is difficult for static analysis to determine
    
    // Using mathematical identity: (x * x) % 2 == 0 for all integers x
    // This is always true but not obvious to analyzers
    
    LLVMContext &Context = BB->getContext();
    IRBuilder<> Builder(BB->getFirstNonPHI());
    
    // Get or create a global counter
    Module *M = BB->getParent()->getParent();
    GlobalVariable *Counter = M->getGlobalVariable("__barrier_opaque_counter");
    
    if (!Counter) {
        Counter = new GlobalVariable(
            *M,
            Type::getInt32Ty(Context),
            false, // not constant
            GlobalValue::PrivateLinkage,
            ConstantInt::get(Type::getInt32Ty(Context), 1),
            "__barrier_opaque_counter"
        );
    }
    
    // Load counter value
    Value *X = Builder.CreateLoad(Type::getInt32Ty(Context), Counter, "opaque.x");
    
    // Compute (x * x) % 2
    Value *Square = Builder.CreateMul(X, X, "opaque.square");
    Value *Mod = Builder.CreateURem(
        Square, 
        ConstantInt::get(Type::getInt32Ty(Context), 2),
        "opaque.mod"
    );
    
    // Compare with 0 (always true)
    Value *Result = Builder.CreateICmpEQ(
        Mod,
        ConstantInt::get(Type::getInt32Ty(Context), 0),
        "opaque.cmp"
    );
    
    // Increment counter for next use (adds more noise)
    Value *Incremented = Builder.CreateAdd(
        X, 
        ConstantInt::get(Type::getInt32Ty(Context), 1)
    );
    Builder.CreateStore(Incremented, Counter);
    
    if (!AlwaysTrue) {
        // Negate for always false
        Result = Builder.CreateNot(Result, "opaque.not");
    }
    
    return Result;
}

BasicBlock* barrier::utils::cloneBasicBlock(BasicBlock *BB, const Twine &NameSuffix) {
    ValueToValueMapTy VMap;
    BasicBlock *Clone = CloneBasicBlock(BB, VMap, NameSuffix, BB->getParent());
    
    // Remap instructions in the cloned block
    for (Instruction &I : *Clone) {
        RemapInstruction(&I, VMap, RF_IgnoreMissingLocals);
    }
    
    return Clone;
}

unsigned char barrier::utils::generateEncryptionKey(unsigned int Seed) {
    // Simple deterministic key generation based on seed
    // In production, would use more sophisticated methods
    std::mt19937 Gen(Seed);
    std::uniform_int_distribution<> Dist(1, 255);
    return static_cast<unsigned char>(Dist(Gen));
}

uint64_t barrier::utils::getRandomValue(uint64_t Min, uint64_t Max) {
    static std::random_device RD;
    static std::mt19937_64 Gen(RD());
    
    std::uniform_int_distribution<uint64_t> Dist(Min, Max);
    return Dist(Gen);
}
