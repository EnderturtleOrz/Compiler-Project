#!/bin/bash

cd dce
../compiler ./sample.m
opt -S -dce ./program.ll -o ./program_dce.ll
opt -S -adce ./program.ll -o ./program_adce.ll
opt -S -mem2reg ./program.ll -o ./program_mem2reg.ll

cd ../const
../compiler ./sample.m
opt -S -constprop ./program.ll -o ./program_constprop.ll

cd ../complex
../compiler ./sample.m
opt -S -constprop ./program.ll -o ./program_constprop.ll
opt -S -mem2reg ./program.ll -o ./program_mem2reg.ll
opt -S -mem2reg -constprop ./program.ll -o ./program_mem2reg_constprop.ll

cd ../O_number
../compiler ./sample.m
opt -S -O1 ./program.ll -o ./program_O1.ll
opt -S -O2 ./program.ll -o ./program_O2.ll
opt -S -O3 ./program.ll -o ./program_O3.ll