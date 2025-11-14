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
 * This file defines the LLVM IR Generator class, which generate LLVM IR file (.ll) given the AST from parser.
 */

 #ifndef CSC4180_IR_GENERATOR_HPP
 #define CSC4180_IR_GENERATOR_HPP
 
 #include <iostream>
 #include <tuple>
 #include <unordered_set>
 #include <unordered_map>
 #include <llvm/IR/IRBuilder.h>
 #include <llvm/IR/LLVMContext.h>
 #include <llvm/IR/Module.h>
 #include <llvm/IR/Value.h>
 
 #include "node.hpp"
 
 /**
  * LLVM IR Generator of Micro Language
  * It takes the AST generated from parser and generate LLVM IR instructions.
  */
 class IR_Generator {
 public:
     IR_Generator(std::ofstream &output)
     : out(output), Builder(Context), TheModule(new llvm::Module("my_module", Context)) {}
 
     /**
      * Export AST to LLVM IR file
      * @param node: root node of an AST
      * @return
      */
     void export_ast_to_llvm_ir(Node* node);
 
 private:
     /**
      * Recursively generate LLVM IR of the given AST tree node
      * @param node: root node of an AST
      * @return
      */

     llvm::Value* get_id_reg(Node* node, llvm::IRBuilder<>& Builder, llvm::Module* TheModule);

     void gen_llvm_ir(Node* node, llvm::IRBuilder<>& Builder, llvm::Module* TheModule);
 
     void gen_llvm_ir_for_read(Node* node, llvm::IRBuilder<>& Builder, llvm::Module* TheModule);
 
     void gen_llvm_ir_for_write(Node* node, llvm::IRBuilder<>& Builder, llvm::Module* TheModule);
 
     void gen_llvm_ir_for_assignment(Node* node, llvm::IRBuilder<>& Builder, llvm::Module* TheModule);
 
     llvm::Value* gen_llvm_ir_for_plus_minus(Node* node, llvm::IRBuilder<>& Builder, llvm::Module* TheModule);
 
     llvm::Value* gen_llvm_ir_for_mul_div(Node* node, llvm::IRBuilder<>& Builder, llvm::Module* TheModule);
  
 private:
     std::ofstream &out;
     std::unordered_map<std::string, llvm::Value*> id_map;
     llvm::LLVMContext Context;
     llvm::IRBuilder<> Builder;
     llvm::Module* TheModule;
 
 };
 
 #endif  // CSC4180_IR_GENERATOR_HPP