#!/bin/bash 
echo "*****************************************************"
# IotStudio generate ${ProjName}.elf, VS Code plugin generate ${ConfigName}.elf
elf=$2.elf
[ -f "$elf" ] || elf=$1.elf
tc32-elf-objcopy -v -O binary $elf  $1.bin

# Support two build directory depths: Eclipse builds under project/.../<project>/ (4 levels), CMake builds under cmake_builds/.../TC32-GCC_Toolchain (3 levels)
SDK_ROOT=""
for d in "../../../../" "../../../"; do
    if [ -f "$d/script/bin_append_crc/bin_append.exe" ]; then
        SDK_ROOT="$d"
        break
    fi
done

echo "check_fw in Windows..."
"$SDK_ROOT/script/tl_check_fw/tl_check_fw2.exe"  $1.bin
	
"$SDK_ROOT/script/bin_append_crc/bin_append.exe" $1.bin $1_NEW.bin 
if [ $? == 0 ];then echo "$1.bin tail add crc finish !";fi;echo "*****************************************************"