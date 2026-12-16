prerequisite
linux System Desktop, oder WSL

git clone https://github.com/fgrothaus/x86-mini-os.git
cd x86-mini-os
sudo apt update
sudo apt install -y build-essential nasm gcc-multilib qemu-system-x86 grub-pc-bin xorriso gdb

run application
make run
