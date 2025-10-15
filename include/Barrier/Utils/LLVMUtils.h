#ifndef BARRIER_UTILS_LLVMUTILS_H
#define BARRIER_UTILS_LLVMUTILS_H

#include "llvm/IR/Function.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Instruction.h"
#include <vector>

namespace barrier {
namespace utils {

/// Utility functions for LLVM IR manipulation

/// Check if a function should be obfuscated
bool shouldObfuscate(llvm::Function *F);

/// Get all basic blocks in a function (excludes entry and return blocks)
std::vector<llvm::BasicBlock*> getObfuscatableBlocks(llvm::Function &F);

/// Create an opaque predicate (always true/false but hard to analyze)
llvm::Value* createOpaquePredicate(llvm::BasicBlock *BB, bool AlwaysTrue = true);

/// Clone a basic block
llvm::BasicBlock* cloneBasicBlock(llvm::BasicBlock *BB, const llvm::Twine &NameSuffix = ".clone");

/// Simple XOR-based string encryption key generation
unsigned char generateEncryptionKey(unsigned int Seed);

/// Get a random value for obfuscation purposes
uint64_t getRandomValue(uint64_t Min, uint64_t Max);

} // namespace utils
} // namespace barrier

#endif // BARRIER_UTILS_LLVMUTILS_H
