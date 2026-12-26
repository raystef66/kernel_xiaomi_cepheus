#!/bin/bash

#set -e

KERNEL_DEFCONFIG=cepheus_defconfig
ANYKERNEL3_DIR=$PWD/AnyKernel3/
FINAL_KERNEL_ZIP=InfiniR_cepheus_v2.02_A16_KSUN.zip

# paths
TC="/home/raystef66/kernel/prebuilts"

PATH=${TC}/clang-r416183b1/bin:${TC}/aarch64/bin:${TC}/arm/bin:$PATH

export LLVM=1
export CC=clang
export CROSS_COMPILE=aarch64-linux-gnu-
export ARCH=arm64
export USE_CCACHE=1

# KernelSU-Next at the pinned commit, plus the patches from this folder. The
# patches are not part of the commit, so check that the right ones are in.
KSU_REPO=https://github.com/KernelSU-Next/KernelSU-Next.git
KSU_COMMIT=$(git rev-parse HEAD:KernelSU-Next) || exit 1
KSU_SUSFS_PATCH=$PWD/KernelSU-Next-susfs-2.4.0-uapi5.patch
KSU_LOGS_PATCH=$PWD/KernelSU-Next-quiet-logs.patch

if [ ! -e KernelSU-Next/.git ]; then
        git clone -b legacy $KSU_REPO KernelSU-Next || exit 1
fi

if [ "$(git -C KernelSU-Next rev-parse HEAD)" != "$KSU_COMMIT" ] ||
   ! git -C KernelSU-Next apply -R --check "$KSU_LOGS_PATCH" "$KSU_SUSFS_PATCH" 2>/dev/null; then
        echo "**** Patching KernelSU-Next ****"
        # Local changes, for example older patches, are kept in git stash
        git -C KernelSU-Next stash push -u -m "before build.sh patched it" || exit 1
        git -C KernelSU-Next cat-file -e "$KSU_COMMIT^{commit}" 2>/dev/null ||
                git -C KernelSU-Next fetch $KSU_REPO legacy || exit 1
        git -C KernelSU-Next checkout -q --detach "$KSU_COMMIT" || exit 1
        git -C KernelSU-Next apply --whitespace=nowarn "$KSU_SUSFS_PATCH" "$KSU_LOGS_PATCH" || exit 1
fi

# The patches bring KernelSU-Next to this version, the commit count doesn't show it
export KSU_VERSION_OVERRIDE=33322
export KSU_VERSION_TAG_OVERRIDE=v3.4.2-legacy-susfs

# Speed up build process
MAKE="./makeparallel"

make O=out ARCH=arm64 cepheus_defconfig

START=$(date +"%s")

make ARCH=arm64 \
        O=out \
        CC=clang \
		AR=llvm-ar \
        LD=ld.lld \
        NM=llvm-nm \
        OBJCOPY=llvm-objcopy \
        OBJDUMP=llvm-objdump \
        STRIP=llvm-strip \
        -j$(nproc --all)
               

echo -e "$yellow**** Verify Image.gz-dtb ****$nocol"
ls $PWD/out/arch/arm64/boot/Image.gz-dtb

echo -e "$yellow**** Verifying AnyKernel3 Directory ****$nocol"
ls $ANYKERNEL3_DIR
echo -e "$yellow**** Removing leftovers ****$nocol"
rm -rf $ANYKERNEL3_DIR/Image.gz-dtb
rm -rf $ANYKERNEL3_DIR/$FINAL_KERNEL_ZIP

echo -e "$yellow**** Copying Image.gz-dtb ****$nocol"
cp $PWD/out/arch/arm64/boot/Image.gz-dtb $ANYKERNEL3_DIR/

echo -e "$yellow**** Time to zip up! ****$nocol"
cd $ANYKERNEL3_DIR/
zip -r9 $FINAL_KERNEL_ZIP * -x README $FINAL_KERNEL_ZIP
cp $ANYKERNEL3_DIR/$FINAL_KERNEL_ZIP /home/raystef66/kernel/$FINAL_KERNEL_ZIP

echo -e "$yellow**** Done, here is your checksum ****$nocol"
cd ..
rm -rf $ANYKERNEL3_DIR/$FINAL_KERNEL_ZIP
rm -rf $ANYKERNEL3_DIR/Image.gz-dtb
rm -rf out/

END=$(date +"%s")
DIFF=$((END - START))
echo -e '\033[01;32m' "Kernel compiled successfully in $((DIFF / 60)) minute(s) and $((DIFF % 60)) seconds" || exit
sha1sum $KERNELDIR/$FINAL_KERNEL_ZIP
