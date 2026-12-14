#include <iostream>
#include <memory>
#include <vector>

// هدرهای LLVM JIT
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/ExecutionEngine/ExecutionEngine.h"
#include "llvm/ExecutionEngine/GenericValue.h"

using namespace llvm;

int main() {
    // ۱. راه‌اندازی موتور JIT روی سخت‌افزار سیستم شما
    InitializeNativeTarget();
    InitializeNativeTargetAsmPrinter();

    auto Context = std::make_unique<LLVMContext>();
    auto ModulePtr = std::make_unique<llvm::Module>("HolyC_JIT_Runner", *Context);
    auto *Module = ModulePtr.get();
    auto Builder = std::make_unique<IRBuilder<>>(*Context);

    // ۲. ساخت یک تابع نمونه با LLVM: int calculate(int x) -> return x * 2 + 10;
    std::vector<Type*> Args(1, Type::getInt32Ty(*Context));
    FunctionType *FT = FunctionType::get(Type::getInt32Ty(*Context), Args, false);
    Function *CalcFunc = Function::Create(FT, Function::ExternalLinkage, "calculate", Module);

    Value *ArgX = &*CalcFunc->arg_begin();
    ArgX->setName("x");

    BasicBlock *BB = BasicBlock::Create(*Context, "entry", CalcFunc);
    Builder->SetInsertPoint(BB);

    Value *Mul = Builder->CreateMul(ArgX, Builder->getInt32(2), "multmp");
    Value *Add = Builder->CreateAdd(Mul, Builder->getInt32(10), "addtmp");
    Builder->CreateRet(Add);

    // ۳. ساخت ExecutionEngine (JIT) برای اجرای آنی روی RAM
    std::string ErrorStr;
    ExecutionEngine *EE = EngineBuilder(std::move(ModulePtr))
                              .setErrorStr(&ErrorStr)
                              .create();

    if (!EE) {
        std::cerr << "[-] JIT Creation Failed: " << ErrorStr << std::endl;
        return 1;
    }

    std::cout << "=== HolyC JIT Execution Engine ===" << std::endl;

    // ۴. اجرای تابع کامپایل‌شده مستقیم روی RAM با مقدار ورودی ۲۵
    std::vector<GenericValue> inputArgs(1);
    inputArgs[0].IntVal = APInt(32, 25); // ورودی x = 25

    GenericValue result = EE->runFunction(CalcFunc, inputArgs);

    // ۵. چاپ خروجی مستقیم روی صفحه
    std::cout << "[+] Result of calculate(25) = " << result.IntVal.getSExtValue() << std::endl;

    delete EE;
    return 0;
}