; ModuleID = './program.ll'
source_filename = "./program.ll"

declare i32 @printf(i8*, ...)

declare i32 @scanf(i8*, ...)

define i32 @main() {
  %A = alloca i32
  store i32 30, i32* %A
  %_printf_format_1 = alloca [4 x i8]
  store [4 x i8] c"%d\0A\00", [4 x i8]* %_printf_format_1
  %_printf_str_1 = getelementptr [4 x i8], [4 x i8]* %_printf_format_1, i32 0, i32 0
  %_tmp_2 = load i32, i32* %A
  %1 = call i32 (i8*, ...) @printf(i8* %_printf_str_1, i32 %_tmp_2)
  ret i32 0
}
