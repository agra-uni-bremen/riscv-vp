int sum(int end) {
	int ans = end;
	for (int i=1; i<end; ++i) {
		ans += i;
	}
	return ans;
}

/*
void getcap_wrapper(unsigned rs1, unsigned rs2, unsigned rd) {
	asm volatile
	(
	"cgetcap %[z], %[x], %[y]\n\t"
	: [z] "=r" (rd)
	: [x] "r" (rs1), [y] "r" (rs2)
	);
}

void seal_wrapper(unsigned rs1, unsigned rs2, unsigned rd) {
	asm volatile
	(
	"cseal %[z], %[x], %[y]\n\t"
	: [z] "=r" (rd)
	: [x] "r" (rs1), [y] "r" (rs2)
	);
}
*/
