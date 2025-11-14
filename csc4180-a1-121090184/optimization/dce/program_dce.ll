; ModuleID = './program.ll'
source_filename = "./program.ll"

declare i32 @printf(i8*, ...)

declare i32 @scanf(i8*, ...)

define i32 @main() {
  %A = alloca i32
  %_scanf_format_1 = alloca [3 x i8]
  store [3 x i8] c"%d\00", [3 x i8]* %_scanf_format_1
  %_scanf_str_1 = getelementptr [3 x i8], [3 x i8]* %_scanf_format_1, i32 0, i32 0
  %1 = call i32 (i8*, ...) @scanf(i8* %_scanf_str_1, i32* %A)
  %_tmp_1 = load i32, i32* %A
  %_tmp_2 = mul i32 %_tmp_1, 2
  %B = alloca i32
  store i32 %_tmp_2, i32* %B
  %_tmp_3 = load i32, i32* %A
  %_tmp_4 = mul i32 %_tmp_3, 3
  %C = alloca i32
  store i32 %_tmp_4, i32* %C
  %_printf_format_1 = alloca [4 x i8]
  store [4 x i8] c"%d\0A\00", [4 x i8]* %_printf_format_1
  %_printf_str_1 = getelementptr [4 x i8], [4 x i8]* %_printf_format_1, i32 0, i32 0
  %_tmp_5 = load i32, i32* %C
  %2 = call i32 (i8*, ...) @printf(i8* %_printf_str_1, i32 %_tmp_5)
  ret i32 0
}
