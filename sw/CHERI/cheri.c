unsigned getBase(unsigned addr, unsigned cap) {
	unsigned base;
	asm volatile (
		"add a2, zero, %[x]\n\t"
		"csethigh a2, a2, %[y]\n\t"
		"cgettype %0, a2\n\t"
		: "=r" (base)
		: [x] "r" (addr), [y] "r" (cap)
		: "a2"	
	);
	
	return (base);	
}

