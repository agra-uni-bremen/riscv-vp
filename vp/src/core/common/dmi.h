#pragma once

#include <stdint.h>

#define BYTES_PER_TAG 8
#define TAG_BITS_PER_ROOT 128

class MemoryDMI {
	uint8_t *mem;
	uint64_t start;
	uint64_t size;
	uint64_t end;
	uint64_t offset;	//spandan

/*spandan-------------------------------------------------------------------------------------------*/
	MemoryDMI(uint8_t *mem, uint64_t start, uint64_t size) : mem(mem), start(start), size(size), end(start + size), \
	offset( (size/(8*BYTES_PER_TAG) + size/(8*BYTES_PER_TAG*TAG_BITS_PER_ROOT)) ) {}
/*spandan-------------------------------------------------------------------------------------------*/

   public:
	static MemoryDMI create_start_end_mapping(uint8_t *mem, uint64_t start, uint64_t end) {
		assert(end > start);
		return create_start_size_mapping(mem, start, end - start);
	}

	static MemoryDMI create_start_size_mapping(uint8_t *mem, uint64_t start, uint64_t size) {
		assert( start + size > start );
		return MemoryDMI(mem, start, size);
	}

	uint8_t *get_raw_mem_ptr() {
		return mem;
	}

/*spandan-----------------------------*/
	bool get_tag(uint64_t addr) {
		uint64_t root_bit_addr = (addr - start)/( (BYTES_PER_TAG) * (TAG_BITS_PER_ROOT) );
		uint64_t root_byte_addr = root_bit_addr/8;
		uint8_t root_byte_offset = root_bit_addr%8;
		uint8_t root_bit_mask = (0b10000000 >> root_byte_offset);
		if (*(mem + (root_byte_addr + start)) & root_bit_mask) 
		//if root bit is 1 check individual tag bits
		{
			uint64_t root_offset = size/( 8 * (BYTES_PER_TAG) * (TAG_BITS_PER_ROOT) );
			uint64_t tag_bit_addr = (addr - start)/8;
			uint64_t tag_byte_addr = tag_bit_addr/8;
			uint8_t tag_byte_offset = tag_bit_addr%8;
			uint8_t tag_bit_mask = (0b10000000 >> tag_byte_offset);
			if (*(mem + (tag_byte_addr + root_offset + start)) & tag_bit_mask)
				return true;
			else return false;
		}
		else return false;
	}

	void set_tag(uint64_t addr, bool tag) {
		uint64_t root_bit_addr = (addr - start)/( (BYTES_PER_TAG) * (TAG_BITS_PER_ROOT) );
		uint64_t root_byte_addr = root_bit_addr/8;
		uint8_t root_byte_offset = root_bit_addr%8;
		uint8_t root_bit_mask = (0b10000000 >> root_byte_offset);

		uint64_t root_offset = size/( 8 * (BYTES_PER_TAG) * (TAG_BITS_PER_ROOT) );
		uint64_t tag_bit_addr = (addr - start)/8;
		uint64_t tag_byte_addr = tag_bit_addr/8;
		uint8_t tag_byte_offset = tag_bit_addr%8;

		uint8_t temp;
		memcpy(&temp,(mem + (root_byte_addr + start)),sizeof(uint8_t));
		if (temp & root_bit_mask) //if root bit 1
		{
			if (tag) { //if tag also 1 just set tag
				uint8_t tag_bit_mask = (0b10000000 >> tag_byte_offset);
				(*(mem + (tag_byte_addr + root_offset + start))) |= tag_bit_mask;
			}
			else { //if tag is 0 check if all tags in the range are 0 and set root
				uint8_t tag_bit_mask = ~(0b10000000 >> tag_byte_offset);
				(*(mem + (tag_byte_addr + root_offset + start))) &= tag_bit_mask;

				bool val = true;
				uint64_t tag_byte_range_start = root_bit_addr * ((TAG_BITS_PER_ROOT)/8);
				uint64_t tag_byte_range_end = tag_byte_range_start + ((TAG_BITS_PER_ROOT)/8);
				for (uint64_t i = tag_byte_range_start; i < tag_byte_range_end; i++) {
					if (*(mem + (i + root_offset + start))) {
						val = false;
						break;
					}
				}
				if (val) (*(mem + (root_byte_addr + start))) &= (~(root_bit_mask));
			}
		}
		else //if root bit is 0
		{
			if (tag) { //if tag is 1, set root 1
				uint8_t tag_bit_mask = (0b10000000 >> tag_byte_offset);
				(*(mem + (tag_byte_addr + root_offset + start))) |= tag_bit_mask;
				(*(mem + (root_byte_addr + start))) |= root_bit_mask;
			}
		}
	}
/*spandan-----------------------------*/

	template <typename T>
	T *get_mem_ptr_to_global_addr(uint64_t addr) {
		assert(contains(addr));
		assert((addr + sizeof(T)) <= end);
		// assert ((addr % sizeof(T)) == 0 && "unaligned access");   //NOTE: due to compressed instructions, fetching
		// can be unaligned
		return reinterpret_cast<T *>(mem + (addr - start));
	}

	template <typename T>
	T load(uint64_t addr) {
		static_assert(std::is_integral<T>::value, "integer type required");
		T ans;
		T *src = get_mem_ptr_to_global_addr<T>(addr);
		// use memcpy to avoid problems with unaligned loads into standard C++ data types
		// see: https://blog.quarkslab.com/unaligned-accesses-in-cc-what-why-and-solutions-to-do-it-properly.html
		memcpy(&ans, src, sizeof(T));
		return ans;
	}

	template <typename T>
	void store(uint64_t addr, T value) {
		static_assert(std::is_integral<T>::value, "integer type required");
		T *dst = get_mem_ptr_to_global_addr<T>(addr);
		memcpy(dst, &value, sizeof(value));
	}

	uint64_t get_start() {
		return start;
	}

	uint64_t get_end() {
		return start + size;
	}

	uint64_t get_size() {
		return size;
	}

	bool contains(uint64_t addr) {
		return addr >= start && addr < end;
	}
};