compiler: compiler.c
	cc -o compiler compiler.c -g -fsanitize=address,undefined -Wall -Wextra

