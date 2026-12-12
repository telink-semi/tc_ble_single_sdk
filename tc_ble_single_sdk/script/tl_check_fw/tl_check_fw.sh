
echo "*****************************************************"
echo "this is post build!! current configure is :$1"

os=$(uname)
echo "OS from uname is: ${os}"


echo $1
echo $2
# IotStudio generate ${ProjName}.elf, VS Code plugin generate ${ConfigName}.elf
elf=$2.elf
[ -f "$elf" ] || elf=$1.elf
tc32-elf-objcopy -v -O binary $elf  $1.bin
#../tl_check_fw2.exe  $1.bin
# Support two build directory depths: Eclipse builds under project/.../<project>/ (4 levels), CMake builds under cmake_builds/.../TC32-GCC_Toolchain (3 levels)
CHECK_FW_DIR=""
for d in "../../../../script/tl_check_fw" "../../../script/tl_check_fw"; do
    if [ -f "$d/check_fw" ] || [ -f "$d/tl_check_fw2.exe" ]; then
        CHECK_FW_DIR="$d"
        break
    fi
done
if [ "${os}" = "Linux" ] ; then
    echo "Linux OS"
    echo "check_fw in Linux..."
    chmod 755 "$CHECK_FW_DIR/check_fw"
    "$CHECK_FW_DIR/check_fw" $1.bin
else
    echo "Windows OS"
    echo "check_fw in Windows..."
    "$CHECK_FW_DIR/tl_check_fw2.exe"  $1.bin
fi
echo  "---------------------------  SDK version info ---------------------------"
str=$(grep -E "[\$]{3}[a-zA-Z0-9 _.]+[\$]{3}" --text -o $1.bin | sed 's/\$//g')
if [ -z "$str" ]; then
    echo "no SDK version found at the end of firmware, please check sdk_version.c and sdk_version.h"
else
    echo "$str"
fi
echo  "---------------------------  SDK version end  ---------------------------"
echo "**************** end of post build ******************"