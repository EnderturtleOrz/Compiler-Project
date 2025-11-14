#!/bin/bash

compare_outputs() {
    local testfile=$1

    lexer_output=$(./lexer "$testfile")
    scanner_output=$(./scanner "$testfile")
    scanner_m_output=$(./scanner "$testfile" -m 2>/dev/null)

    if [ "$lexer_output" == "$scanner_output" ] && [ "$scanner_output" == "$scanner_m_output" ]; then
        echo "All outputs are the same for $testfile."
    else
        echo "Outputs differ for $testfile."
        if [ "$lexer_output" != "$scanner_output" ]; then
            echo "Difference between lexer and scanner for $testfile:"
            diff <(echo "$lexer_output") <(echo "$scanner_output")
        fi
        if [ "$scanner_output" != "$scanner_m_output" ]; then
            echo "Difference between scanner and scanner -m for $testfile:"
            diff <(echo "$scanner_output") <(echo "$scanner_m_output")
        fi
    fi
}

for i in {0..5}; do
    testfile="../testcases/test$i.oat"
    if [ -f "$testfile" ]; then
        compare_outputs "$testfile"
    else
        echo "Test file $testfile does not exist."
    fi
done