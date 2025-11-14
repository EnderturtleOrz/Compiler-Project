all: parser.cpp lexer.l
	g++ parser.cpp -o parser
	flex -o lexer.cpp lexer.l
	g++ lexer.cpp -o lexer

clean:
	rm parser lexer lexer.cpp First_Follow_Sets.tsv LL1_Table.tsv