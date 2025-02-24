typedef struct Capability {
	unsigned addr;
	unsigned caps;	
} Capability;

Capability create_ddc_aux() {
	const unsigned ddc_addr = 0;
	const unsigned ddc_caps = (0b111111111101 << 20) | (15 << 16) | (0b1 << 15) | \
			(0b1 << 14) | (0b1111 << 10) | (0b10 << 8) | 0b1;
			
	Capability ddc_aux;
	ddc_aux.addr = ddc_addr;
	ddc_aux.caps = ddc_caps;
	
	return (ddc_aux);
}

unsigned getBase(Capability C) {
	unsigned base;
	asm volatile (
		"add a2, zero, %[x]\n\t"
		"csethigh a2, a2, %[y]\n\t"
		"cgetbase %0, a2\n\t"
		: "=r" (base)
		: [x] "r" (C.addr), [y] "r" (C.caps)
		: "a2"	
	);
	
	return (base);	
}

unsigned getTop(Capability C) {
	unsigned top;
	asm volatile (
		"add a2, zero, %[x]\n\t"
		"csethigh a2, a2, %[y]\n\t"
		"cgettop %0, a2\n\t"
		: "=r" (top)
		: [x] "r" (C.addr), [y] "r" (C.caps)
		: "a2"	
	);
	
	return (top);
}

unsigned buildCap(Capability newcap, unsigned authority) {
	switch (authority) {
		case 0:
		asm volatile (
		    "add a2, zero, %[x]\n\t"
		    "csethigh a2, a2, %[y]\n\t"
		    "cbuildcap a3, zero, a2\n\t"
		    : /* Outputs */
		    : [x] "r" (newcap.addr), [y] "r" (newcap.caps)  /* Inputs */
		    : "a2", "a3"  /* Clobbers */
		);
		return (1);
		
		default:
		return (0);
	}
}
























