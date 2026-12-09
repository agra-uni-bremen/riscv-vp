# The VP builds SystemC 3 from the submodule in vp/src/vendor/systemc, so the image needs
# no SystemC package.
FROM alpine:3.19

RUN apk update && apk add --no-cache build-base cmake boost-dev \
	git gcc-riscv-none-elf g++-riscv-none-elf newlib-riscv-none-elf \
	gdb-multiarch python3

RUN adduser -G users -g 'RISC-V VP User' -D riscv-vp
ADD --chown=riscv-vp:users . /home/riscv-vp/riscv-vp
RUN su - riscv-vp -c 'env MAKEFLAGS="-j$(nproc)" make -C /home/riscv-vp/riscv-vp'
RUN su - riscv-vp -c 'echo export RISCV_PREFIX=\"riscv-none-elf-\" >> /home/riscv-vp/.profile'
RUN su - riscv-vp -c 'echo export PATH=\"$PATH:/home/riscv-vp/riscv-vp/vp/build/bin\" >> /home/riscv-vp/.profile'
CMD su - riscv-vp
