#!/bin/bash

make

mkdir -p ../results

echo "Use Assignment 2 to generate the tokens"

for i in {0..4}
do
    echo "Running test case $i"
    ./lexer ../testcases/test$i.oat > ../results/test$i-my-tokens.txt
    ./parser ../results/test$i-my-tokens.txt -e -c ../results/test$i-my-cst.dot -a ../results/test$i-my-ast.dot
    dot -Tpng ../results/test$i-my-cst.dot -o ../results/test$i-my-cst.png
    dot -Tpng ../results/test$i-my-ast.dot -o ../results/test$i-my-ast.png
done

echo "Use provided tokens"

for i in {0..4}
do
    echo "Running test case $i"
    ./parser ../testcases/test$i-tokens.txt -c ../results/test$i-cst.dot
    dot -Tpng ../results/test$i-cst.dot -o ../results/test$i-cst.png
done