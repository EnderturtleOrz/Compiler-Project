/**
 * --------------------------------------
 * CUHK-SZ CSC4180: Compiler Construction
 * Assignment 1: Micro Language Compiler
 * --------------------------------------
 * Author: Mr.Liu Yuxuan
 * Position: Teaching Assisant
 * Date: January 25th, 2024
 * Email: yuxuanliu1@link.cuhk.edu.cn
 * 
 * This file defines the LLVM IR Generator class, which generate LLVM IR (.ll) file given the AST from parser.
 */

#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_os_ostream.h>
#include <fstream>
#include "ir_generator.hpp"

using namespace llvm;

Value* IR_Generator::get_id_reg(Node* node, IRBuilder<>& Builder, Module* TheModule) {
    if (node->symbol_class != SymbolClass::ID) {
        printf("Error: Node is not an identifier\n");
        return nullptr;
    }

    if (!Builder.GetInsertBlock()) {
        printf("Error: Builder does not have a valid insertion point\n");
        return nullptr;
    }

    auto it = id_map.find(node->lexeme);
    if (it != id_map.end()) {
        return it->second;
    } else {
        Value* alloca = Builder.CreateAlloca(Builder.getInt32Ty(), nullptr, node->lexeme);
        id_map[node->lexeme] = alloca;
        return alloca;
    }
}

void IR_Generator::export_ast_to_llvm_ir(Node* node) {
    LLVMContext Context;
    Module* TheModule = new Module("my_module", Context);
    IRBuilder<> Builder(Context);

    // Declare printf and scanf functions
    std::vector<Type*> printfArgs;
    printfArgs.push_back(Builder.getInt8PtrTy());
    FunctionType* printfType = FunctionType::get(Builder.getInt32Ty(), printfArgs, true);
    Function* printfFunc = Function::Create(printfType, Function::ExternalLinkage, "printf", TheModule);

    std::vector<Type*> scanfArgs;
    scanfArgs.push_back(Builder.getInt8PtrTy());
    FunctionType* scanfType = FunctionType::get(Builder.getInt32Ty(), scanfArgs, true);
    Function* scanfFunc = Function::Create(scanfType, Function::ExternalLinkage, "scanf", TheModule);

    // Define main function
    FunctionType* mainType = FunctionType::get(Builder.getInt32Ty(), false);
    Function* mainFunc = Function::Create(mainType, Function::ExternalLinkage, "main", TheModule);
    BasicBlock* entry = BasicBlock::Create(Context, "entry", mainFunc);
    Builder.SetInsertPoint(entry);

    // Recursively generate LLVM IR on AST
    gen_llvm_ir(node, Builder, TheModule);

    // Generate return
    Builder.CreateRet(Builder.getInt32(0));

    // Verify the module
    verifyModule(*TheModule, &errs());

    // Print the generated LLVM IR
    raw_os_ostream llvm_out(out);
    TheModule->print(llvm_out, nullptr);

    delete TheModule;
}

void IR_Generator::gen_llvm_ir(Node* node, IRBuilder<>& Builder, Module* TheModule) {
    // For Non-Terminal Symbol, iterate all its children
    if (!is_terminal_symbol(node->symbol_class)) {
        for (auto child : node->children)
            gen_llvm_ir(child, Builder, TheModule);
        return;
    }
    // For Terminal Symbols, do case-by-case IR generation
    switch (node->symbol_class) {
        case SymbolClass::READ: {
            gen_llvm_ir_for_read(node, Builder, TheModule);
            return;
        }
        case SymbolClass::WRITE: {
            gen_llvm_ir_for_write(node, Builder, TheModule);
            return;
        }
        case SymbolClass::ASSIGNOP: {
            gen_llvm_ir_for_assignment(node, Builder, TheModule);
            return;
        }
        default:
            printf("IR generation for %s is not supported yet.\n");
    }
}

void IR_Generator::gen_llvm_ir_for_read(Node* node, IRBuilder<>& Builder, Module* TheModule) {
    size_t num_children = node->children.size();
    if (num_children == 0) {
        printf("Error: READ must have at least one child\n");
        return;
    }

    // Allocate memory for value to read
    for (auto &child : node->children) {
        if (child->symbol_class != SymbolClass::ID) {
            printf("Error: every child of READ should be an identifier\n");
            return;
        }
        Value* unused = get_id_reg(child, Builder, TheModule);
    }

    // Allocate memory for format string
    size_t num_format_bytes = 3 * num_children;
    Value* format_alloca = Builder.CreateAlloca(ArrayType::get(Builder.getInt8Ty(), num_format_bytes), nullptr, "scanf_fmt");
    
    // Write content to format string
    std::string format_str = "%d";
    for (int i = 1; i < num_children; ++i)
        format_str += " %d";
    Builder.CreateStore(ConstantDataArray::getString(Context, format_str), format_alloca);

    // Get pointer to format string
    Value* format_ptr = Builder.CreateGEP(format_alloca, {Builder.getInt32(0), Builder.getInt32(0)}, "scanf_fmt_str");

    // Call scanf function
    std::vector<Value*> args;
    args.push_back(format_ptr);
    for (auto &child : node->children) {
        args.push_back(get_id_reg(child, Builder, TheModule));
    }
    Builder.CreateCall(TheModule->getFunction("scanf"), args);
}

void IR_Generator::gen_llvm_ir_for_write(Node* node, IRBuilder<>& Builder, Module* TheModule) {
    size_t num_children = node->children.size();
    if (num_children == 0) {
        printf("Error: WRITE must have at least one child\n");
        return;
    }

    // Allocate memory for format string
    size_t num_format_bytes = 3 * num_children + 1;
    Value* format_alloca = Builder.CreateAlloca(ArrayType::get(Builder.getInt8Ty(), num_format_bytes), nullptr, "printf_fmt");

    // Write content to format string
    std::string format_str = "%d";
    for (int i = 1; i < num_children; ++i)
        format_str += " %d";
    format_str += "\n";

    Builder.CreateStore(ConstantDataArray::getString(Context, format_str), format_alloca);

    // Get pointer to format string
    Value* format_ptr = Builder.CreateGEP(format_alloca->getType()->getPointerElementType(), format_alloca, {Builder.getInt32(0), Builder.getInt32(0)}, "printf_fmt_str");

    // Prepare data array to print
    std::vector<Value*> args;
    args.push_back(format_ptr);
    for (auto &child : node->children) {
        Value* val = nullptr;
        switch (child->symbol_class) {
            case SymbolClass::ID:
                val = Builder.CreateLoad(Builder.getInt32Ty(), get_id_reg(child, Builder, TheModule), "load_write");
                break;
            case SymbolClass::INTLITERAL:
                val = Builder.getInt32(std::stoi(child->lexeme));
                break;
            case SymbolClass::PLUSOP:
            case SymbolClass::MINUSOP:
                val = gen_llvm_ir_for_plus_minus(child, Builder, TheModule);
                break;
            case SymbolClass::MULTIOP:
            case SymbolClass::DIVIDEOP:
                val = gen_llvm_ir_for_mul_div(child, Builder, TheModule);
                break;
            default:
                std::cerr << "Error: invalid data for printf: " << child->lexeme << "\n";
                return;
        }
        args.push_back(val);
    }

    // Call printf function
    Builder.CreateCall(TheModule->getFunction("printf"), args);
}

void IR_Generator::gen_llvm_ir_for_assignment(Node* node, IRBuilder<>& Builder, Module* TheModule) {
    if (node->children.size() != 2) {
        printf("Error: ASSIGNOP should have only two children\n");
        return;
    }

    Value* lhs = nullptr;
    Value* rhs = nullptr;

    // Generate LLVM IR for the left-hand side operand
    switch (node->children[0]->symbol_class) {
        case SymbolClass::ID:
            lhs = get_id_reg(node->children[0], Builder, TheModule);
            break;
        default:
            printf("Error: ASSIGNOP's left child should be an ID\n");
            return;
    }

    // Generate LLVM IR for the right-hand side operand
    switch (node->children[1]->symbol_class) {
        case SymbolClass::ID:
            rhs = Builder.CreateLoad(Builder.getInt32Ty(), get_id_reg(node->children[1], Builder, TheModule), "load_rhs");
            break;
        case SymbolClass::INTLITERAL:
            rhs = Builder.getInt32(std::stoi(node->children[1]->lexeme));
            break;
        case SymbolClass::PLUSOP:
        case SymbolClass::MINUSOP:
            rhs = gen_llvm_ir_for_plus_minus(node->children[1], Builder, TheModule);
            break;
        case SymbolClass::MULTIOP:
        case SymbolClass::DIVIDEOP:
            rhs = gen_llvm_ir_for_mul_div(node->children[1], Builder, TheModule);
            break;
        default:
            printf("Error: ASSIGNOP's right child is not either ID or INTLITERAL\n");
            return;
    }

    lhs = get_id_reg(node->children[0], Builder, TheModule);

    // Generate the store instruction
    Builder.CreateStore(rhs, lhs);
}

Value* IR_Generator::gen_llvm_ir_for_plus_minus(Node* node, IRBuilder<>& Builder, Module* TheModule) {
    if (node->children.size() != 2) {
        printf("Error: PLUS/MINUS OPs should have only two children\n");
        return nullptr;
    }

    Value* lhs = nullptr;
    Value* rhs = nullptr;

    // Generate LLVM IR for the left-hand side operand
    switch (node->children[0]->symbol_class) {
        case SymbolClass::ID:
            lhs = Builder.CreateLoad(Builder.getInt32Ty(), get_id_reg(node->children[0], Builder, TheModule), "load_lhs");
            break;
        case SymbolClass::INTLITERAL:
            lhs = Builder.getInt32(std::stoi(node->children[0]->lexeme));
            break;
        case SymbolClass::PLUSOP:
        case SymbolClass::MINUSOP:
            lhs = gen_llvm_ir_for_plus_minus(node->children[0], Builder, TheModule);
            break;
        case SymbolClass::MULTIOP:
        case SymbolClass::DIVIDEOP:
            lhs = gen_llvm_ir_for_mul_div(node->children[0], Builder, TheModule);
            break;
        default:
            printf("Error: invalid symbol class for PLUSOP children\n");
            return nullptr;
    }

    // Generate LLVM IR for the right-hand side operand
    switch (node->children[1]->symbol_class) {
        case SymbolClass::ID:
            rhs = Builder.CreateLoad(Builder.getInt32Ty(), get_id_reg(node->children[1], Builder, TheModule), "load_rhs");
            break;
        case SymbolClass::INTLITERAL:
            rhs = Builder.getInt32(std::stoi(node->children[1]->lexeme));
            break;
        case SymbolClass::PLUSOP:
        case SymbolClass::MINUSOP:
            rhs = gen_llvm_ir_for_plus_minus(node->children[1], Builder, TheModule);
            break;
        case SymbolClass::MULTIOP:
        case SymbolClass::DIVIDEOP:
            rhs = gen_llvm_ir_for_mul_div(node->children[1], Builder, TheModule);
            break;
        default:
            printf("Error: invalid symbol class for PLUSOP children\n");
            return nullptr;
    }

    // Generate the LLVM IR for the addition or subtraction operation
    Value* result = nullptr;
    if (node->symbol_class == SymbolClass::PLUSOP) {
        result = Builder.CreateAdd(lhs, rhs, "add");
    } else if (node->symbol_class == SymbolClass::MINUSOP) {
        result = Builder.CreateSub(lhs, rhs, "sub");
    }
    return result;
}

Value* IR_Generator::gen_llvm_ir_for_mul_div(Node* node, IRBuilder<>& Builder, Module* TheModule) {
    if (node->children.size() != 2) {
        printf("Error: MUL/DIV OPs should have only two children\n");
        return nullptr;
    }

    Value* lhs = nullptr;
    Value* rhs = nullptr;

    // Generate LLVM IR for the left-hand side operand
    switch (node->children[0]->symbol_class) {
        case SymbolClass::ID:
            lhs = Builder.CreateLoad(Builder.getInt32Ty(), get_id_reg(node->children[0], Builder, TheModule), "load_lhs");
            break;
        case SymbolClass::INTLITERAL:
            lhs = Builder.getInt32(std::stoi(node->children[0]->lexeme));
            break;
        case SymbolClass::PLUSOP:
        case SymbolClass::MINUSOP:
            lhs = gen_llvm_ir_for_plus_minus(node->children[0], Builder, TheModule);
            break;
        case SymbolClass::MULTIOP:
        case SymbolClass::DIVIDEOP:
            lhs = gen_llvm_ir_for_mul_div(node->children[0], Builder, TheModule);
            break;
        default:
            printf("Error: invalid symbol class for MUL/DIVOP children\n");
            return nullptr;
    }

    // Generate LLVM IR for the right-hand side operand
    switch (node->children[1]->symbol_class) {
        case SymbolClass::ID:
            rhs = Builder.CreateLoad(Builder.getInt32Ty(), get_id_reg(node->children[1], Builder, TheModule), "load_rhs");
            break;
        case SymbolClass::INTLITERAL:
            rhs = Builder.getInt32(std::stoi(node->children[1]->lexeme));
            break;
        case SymbolClass::PLUSOP:
        case SymbolClass::MINUSOP:
            rhs = gen_llvm_ir_for_plus_minus(node->children[1], Builder, TheModule);
            break;
        case SymbolClass::MULTIOP:
        case SymbolClass::DIVIDEOP:
            rhs = gen_llvm_ir_for_mul_div(node->children[1], Builder, TheModule);
            break;
        default:
            printf("Error: invalid symbol class for MUL/DIVOP children\n");
            return nullptr;
    }

    // Generate the LLVM IR for the multiplication or division operation
    Value* result = nullptr;
    if (node->symbol_class == SymbolClass::MULTIOP) {
        result = Builder.CreateMul(lhs, rhs, "mul");
    } else if (node->symbol_class == SymbolClass::DIVIDEOP) {
        result = Builder.CreateSDiv(lhs, rhs, "div");
    }
    return result;
}