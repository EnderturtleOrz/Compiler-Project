; Declare printf
declare i32 @printf(i8*, ...)

; Declare scanf
declare i32 @scanf(i8*, ...)

define i32 @main() {
	%A = alloca i32
	store i32 2, i32* %A
	%_tmp_1 = load i32, i32* %A
	%_tmp_2 = sdiv i32 4, %_tmp_1
	%_tmp_3 = mul i32 %_tmp_2, 2
	%B = alloca i32
	store i32 %_tmp_3, i32* %B
	%_tmp_4 = load i32, i32* %A
	%_tmp_5 = mul i32 %_tmp_4, 2
	%_tmp_6 = sdiv i32 4, %_tmp_5
	%C = alloca i32
	store i32 %_tmp_6, i32* %C
	%_printf_format_1 = alloca [7 x i8]
	store [7 x i8] c"%d %d\0A\00", [7 x i8]* %_printf_format_1
	%_printf_str_1 = getelementptr [7 x i8], [7 x i8]* %_printf_format_1, i32 0, i32 0
	%_tmp_7 = load i32, i32* %B
	%_tmp_8 = load i32, i32* %C
	call i32 (i8*, ...) @printf(i8* %_printf_str_1, i32 %_tmp_7, i32 %_tmp_8)
	ret i32 0
}
