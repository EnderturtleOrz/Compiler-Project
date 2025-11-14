; ModuleID = './program.ll'
source_filename = "./program.ll"

declare i32 @printf(i8*, ...)

declare i32 @scanf(i8*, ...)

define i32 @main() {
  %_tmp_2 = mul i32 10, 2
  %_tmp_4 = add i32 %_tmp_2, 20
  %_printf_format_1 = alloca [4 x i8]
  store [4 x i8] c"%d\0A\00", [4 x i8]* %_printf_format_1
  %_printf_str_1 = getelementptr [4 x i8], [4 x i8]* %_printf_format_1, i32 0, i32 0
  %1 = call i32 (i8*, ...) @printf(i8* %_printf_str_1, i32 %_tmp_4)
  ret i32 0
}
