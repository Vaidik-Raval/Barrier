#include "Barrier/Passes/StringEncryption.h"
#include "Barrier/Utils/LLVMUtils.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/GlobalVariable.h"
#include "llvm/Support/raw_ostream.h"
#include <vector>

using namespace llvm;
using namespace barrier::passes;

PreservedAnalyses StringEncryptionPass::run(Module &M, ModuleAnalysisManager &AM) {
    if (runOnModule(M)) {
        return PreservedAnalyses::none();
    }
    return PreservedAnalyses::all();
}

bool StringEncryptionPass::runOnModule(Module &M) {
    encryptStrings(M);
    return true;
}

void StringEncryptionPass::encryptStrings(Module &M) {
    LLVMContext &Context = M.getContext();
    std::vector<GlobalVariable*> StringGlobals;
    
    // Find all constant string globals
    for (GlobalVariable &GV : M.globals()) {
        if (!GV.isConstant() || !GV.hasInitializer()) {
            continue;
        }
        
        if (auto *ConstData = dyn_cast<ConstantDataArray>(GV.getInitializer())) {
            if (ConstData->isString()) {
                StringGlobals.push_back(&GV);
            }
        }
    }
    
    if (StringGlobals.empty()) {
        return;
    }
    
    // Create decryption function
    Function *DecryptFunc = createDecryptionFunction(M);
    
    // Process each string
    for (GlobalVariable *GV : StringGlobals) {
        auto *ConstData = cast<ConstantDataArray>(GV->getInitializer());
        std::string OriginalStr = ConstData->getAsString().str();
        
        if (OriginalStr.empty() || OriginalStr.size() > 1024) {
            continue; // Skip empty or very long strings
        }
        
        // Generate encryption key
        unsigned char Key = barrier::utils::generateEncryptionKey(
            static_cast<unsigned int>(OriginalStr.size()));
        
        // Encrypt the string
        std::vector<uint8_t> EncryptedData;
        for (char C : OriginalStr) {
            EncryptedData.push_back(static_cast<uint8_t>(C ^ Key));
        }
        
        // Create encrypted global
        Constant *EncryptedArray = ConstantDataArray::get(
            Context, ArrayRef<uint8_t>(EncryptedData));
        
        GlobalVariable *EncryptedGV = new GlobalVariable(
            M,
            EncryptedArray->getType(),
            true, // is constant
            GV->getLinkage(),
            EncryptedArray,
            GV->getName() + ".enc"
        );
        
        // Create key global
        GlobalVariable *KeyGV = new GlobalVariable(
            M,
            Type::getInt8Ty(Context),
            true,
            GlobalValue::PrivateLinkage,
            ConstantInt::get(Type::getInt8Ty(Context), Key),
            GV->getName() + ".key"
        );
        
        // Create a buffer for decrypted string (non-constant)
        GlobalVariable *DecryptedBuffer = new GlobalVariable(
            M,
            ArrayType::get(Type::getInt8Ty(Context), OriginalStr.size() + 1),
            false, // NOT constant
            GlobalValue::PrivateLinkage,
            ConstantAggregateZero::get(
                ArrayType::get(Type::getInt8Ty(Context), OriginalStr.size() + 1)),
            GV->getName() + ".dec"
        );
        
        // Insert decryption call at module initialization
        // For simplicity, we'll add it to a global constructor
        FunctionType *CtorType = FunctionType::get(Type::getVoidTy(Context), false);
        Function *Ctor = Function::Create(
            CtorType,
            GlobalValue::InternalLinkage,
            "string.decrypt.ctor",
            &M
        );
        
        BasicBlock *CtorBB = BasicBlock::Create(Context, "entry", Ctor);
        IRBuilder<> Builder(CtorBB);
        
        // Call decryption function
        Value *Args[] = {
            Builder.CreatePointerCast(EncryptedGV, Type::getInt8PtrTy(Context)),
            Builder.CreatePointerCast(DecryptedBuffer, Type::getInt8PtrTy(Context)),
            ConstantInt::get(Type::getInt32Ty(Context), OriginalStr.size()),
            Builder.CreateLoad(Type::getInt8Ty(Context), KeyGV)
        };
        
        Builder.CreateCall(DecryptFunc, Args);
        Builder.CreateRetVoid();
        
        // Add to global constructors
        appendToGlobalCtors(M, Ctor, 65535);
        
        // Replace all uses of original string with decrypted buffer
        GV->replaceAllUsesWith(
            ConstantExpr::getPointerCast(DecryptedBuffer, GV->getType()));
        
        // Mark original for deletion
        GV->eraseFromParent();
    }
}

Function* StringEncryptionPass::createDecryptionFunction(Module &M) {
    LLVMContext &Context = M.getContext();
    
    // Check if already exists
    if (Function *F = M.getFunction("__barrier_decrypt_string")) {
        return F;
    }
    
    // void __barrier_decrypt_string(char* encrypted, char* output, int len, char key)
    Type *VoidTy = Type::getVoidTy(Context);
    Type *Int8PtrTy = Type::getInt8PtrTy(Context);
    Type *Int32Ty = Type::getInt32Ty(Context);
    Type *Int8Ty = Type::getInt8Ty(Context);
    
    FunctionType *FT = FunctionType::get(
        VoidTy,
        {Int8PtrTy, Int8PtrTy, Int32Ty, Int8Ty},
        false
    );
    
    Function *F = Function::Create(
        FT,
        GlobalValue::InternalLinkage,
        "__barrier_decrypt_string",
        &M
    );
    
    // Set parameter names
    auto ArgIt = F->arg_begin();
    Value *Encrypted = ArgIt++;
    Encrypted->setName("encrypted");
    Value *Output = ArgIt++;
    Output->setName("output");
    Value *Len = ArgIt++;
    Len->setName("len");
    Value *Key = ArgIt++;
    Key->setName("key");
    
    // Create function body
    BasicBlock *Entry = BasicBlock::Create(Context, "entry", F);
    BasicBlock *LoopCond = BasicBlock::Create(Context, "loop.cond", F);
    BasicBlock *LoopBody = BasicBlock::Create(Context, "loop.body", F);
    BasicBlock *LoopEnd = BasicBlock::Create(Context, "loop.end", F);
    
    IRBuilder<> Builder(Entry);
    
    // Initialize counter
    AllocaInst *Counter = Builder.CreateAlloca(Int32Ty, nullptr, "i");
    Builder.CreateStore(ConstantInt::get(Int32Ty, 0), Counter);
    Builder.CreateBr(LoopCond);
    
    // Loop condition: i < len
    Builder.SetInsertPoint(LoopCond);
    Value *I = Builder.CreateLoad(Int32Ty, Counter, "i.load");
    Value *Cmp = Builder.CreateICmpSLT(I, Len, "cmp");
    Builder.CreateCondBr(Cmp, LoopBody, LoopEnd);
    
    // Loop body: output[i] = encrypted[i] ^ key
    Builder.SetInsertPoint(LoopBody);
    I = Builder.CreateLoad(Int32Ty, Counter);
    Value *EncPtr = Builder.CreateGEP(Int8Ty, Encrypted, I);
    Value *EncByte = Builder.CreateLoad(Int8Ty, EncPtr);
    Value *DecByte = Builder.CreateXor(EncByte, Key);
    Value *OutPtr = Builder.CreateGEP(Int8Ty, Output, I);
    Builder.CreateStore(DecByte, OutPtr);
    
    // Increment counter
    Value *NextI = Builder.CreateAdd(I, ConstantInt::get(Int32Ty, 1));
    Builder.CreateStore(NextI, Counter);
    Builder.CreateBr(LoopCond);
    
    // Loop end: add null terminator
    Builder.SetInsertPoint(LoopEnd);
    Value *NullPtr = Builder.CreateGEP(Int8Ty, Output, Len);
    Builder.CreateStore(ConstantInt::get(Int8Ty, 0), NullPtr);
    Builder.CreateRetVoid();
    
    return F;
}
