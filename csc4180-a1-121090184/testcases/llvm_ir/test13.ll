; Declare printf
declare i32 @printf(i8*, ...)

; Declare scanf
declare i32 @scanf(i8*, ...)

define i32 @main() {
	%A = alloca i32
	store i32 2, i32* %A
	%_tmp_1 = load i32, i32* %A
	%_tmp_2 = load i32, i32* %A
	%_tmp_3 = mul i32 %_tmp_1, %_tmp_2
	%_tmp_4 = sdiv i32 4, %_tmp_3
	%_tmp_5 = add i32 1, %_tmp_4
	%_tmp_6 = load i32, i32* %A
	%_tmp_7 = mul i32 %_tmp_6, 0
	%_tmp_8 = add i32 %_tmp_5, %_tmp_7
	%B = alloca i32
	store i32 %_tmp_8, i32* %B
	%_printf_format_1 = alloca [4 x i8]
	store [4 x i8] c"%d\0A\00", [4 x i8]* %_printf_format_1
	%_printf_str_1 = getelementptr [4 x i8], [4 x i8]* %_printf_format_1, i32 0, i32 0
	%_tmp_9 = load i32, i32* %B
	call i32 (i8*, ...) @printf(i8* %_printf_str_1, i32 %_tmp_9)
	ret i32 0
}
