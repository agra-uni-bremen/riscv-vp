int sum(int end);
void cheri_wrapper(unsigned rs1, unsigned rs2, unsigned rd);

int x = 5;
int y;

int main() {
	int a = 6;
	int b = 2;
	int c = 0;
	a = a + b + x + y;
	a = sum(a);
	//cheri_wrapper(a,0,b);
	
	asm volatile
        (
        "cheri %[z], %[x], %[y]\n\t"
        : [z] "=r" (b)
        : [x] "r" (a), [y] "r" (c)
        );
	
	return a;
}
