typedef struct Capability {
	unsigned addr;
	unsigned caps;	
} Capability;

Capability create_ddc_aux();
unsigned getBase(Capability C);
unsigned getTop(Capability C);
unsigned buildCap(Capability newcap, unsigned authority);

/*
int main() {
	Capability C = create_ddc_aux();
	
	//unsigned base = getBase(C);
	//return (base);
	
	unsigned top = getTop(C);
	return (top);
}
*/

int main() {
	Capability newcap = create_ddc_aux();
	unsigned truth = buildCap(newcap, 0);
	
	return (truth);
}
