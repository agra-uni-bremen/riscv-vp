int sum(int end) {
	int ans = end;
	for (int i=1; i<end; ++i) {
		ans += i;
	}
	return ans;
}


void cheri_wrapper(unsigned rs1, unsigned rs2, unsigned rd) {
	asm volatile
	(
	"cheri %[z], %[x], %[y]\n\t"
	: [z] "=r" (rd)
	: [x] "r" (rs1), [y] "r" (rs2)
	);
}
