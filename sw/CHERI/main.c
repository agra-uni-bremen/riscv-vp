unsigned getBase(unsigned addr, unsigned cap);


int main() {
	unsigned addr = 0;
	unsigned cap = (0b111111111101 << 20) | (15 << 16) | (0b1 << 15) | \
			(0b1 << 14) | (0b1111 << 10) | (0b10 << 8) | 0b1;

	unsigned base = getBase(addr, cap);
	
	return (base);
}
