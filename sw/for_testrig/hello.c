#include <cheri_init_globals.h>
#ifdef RV64
#include <cheri/cheric.h>
#else
#include <cheric.h>
#endif
/*
#include "errno.h"
#include "stdio.h"
#include "string.h"
#include "unistd.h"
*/
int sum(int end);

int x = 5;
int y;
void init_globals(){
	cheri_init_globals_3(__builtin_cheri_global_data_get(),
 	__builtin_cheri_program_counter_get(),
 	__builtin_cheri_global_data_get());
}

int main() {
	//int a = 6;
	//int b = 2;
	//int c = 0;
	//a = a + b + x + y;
	//a = sum(a);
	while (1)
//	putchar('b');
//	putchar('c');
//	putchar('\n');
//	printf("  X Test\n");
	return (0);
}

/*#include "stdio.h"
#include "errno.h"
#include "string.h"
#include "unistd.h"
#include <cheri_init_globals.h>



int main(int argc, char **argv) {
	int n = printf("ABCDEFX %s\n", "Done");
	int e = errno;
	puts(strerror(e));

	puts ("Hello World!");
/*	puts ("  Hello World!");
	puts (" X A ");
	putchar('a');
	putchar('b');
	putchar('c');
	putchar('\n');
	printf("  X Test\n");
	printf("%d\n", 12);

	printf("Should print 1.2: %f\n", 1.2f);
*/
/*	return 0;
}*/
