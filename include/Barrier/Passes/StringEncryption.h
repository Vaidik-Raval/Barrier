#ifndef BARRIER_PASSES_STRINGENCRYPTION_H
#define BARRIER_PASSES_STRINGENCRYPTION_H

#include "llvm/IR/PassManager.h"
#include "llvm/Pass.h"

namespace barrier {
namespace passes {

/// String Encryption Pass
/// Encrypts constant strings and adds runtime decryption
class StringEncryptionPass : public llvm::PassInfoMixin<StringEncryptionPass> {
public:
    llvm::PreservedAnalyses run(llvm::Module &M, llvm::ModuleAnalysisManager &AM);
    
    static bool isRequired() { return true; }
    
private:
    bool runOnModule(llvm::Module &M);
    void encryptStrings(llvm::Module &M);
    llvm::Function* createDecryptionFunction(llvm::Module &M);
};

} // namespace passes
} // namespace barrier

#endif // BARRIER_PASSES_STRINGENCRYPTION_H
