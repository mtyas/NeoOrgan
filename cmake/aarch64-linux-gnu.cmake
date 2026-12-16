# Cross-compilation toolchain for 64-bit Linux (aarch64).
#
# With a normal Debian/Ubuntu cross setup (crossbuild-essential-arm64 plus
# lib<name>-dev:arm64 packages) no extra configuration is needed. For a
# relocatable sysroot, set NEOORGAN_ARM64_SYSROOT to its root directory.

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

if(DEFINED ENV{NEOORGAN_ARM64_SYSROOT} AND NOT "$ENV{NEOORGAN_ARM64_SYSROOT}" STREQUAL "")
    set(NEOORGAN_ARM64_SYSROOT "$ENV{NEOORGAN_ARM64_SYSROOT}"
        CACHE PATH "Root of the aarch64 sysroot" FORCE)
endif()
set(NEOORGAN_ARM64_SYSROOT "" CACHE PATH "Root of the aarch64 sysroot")

if(NEOORGAN_ARM64_SYSROOT)
    set(CMAKE_SYSROOT "${NEOORGAN_ARM64_SYSROOT}")
    set(_neoorgan_emulator_prefix "${NEOORGAN_ARM64_SYSROOT}/usr/aarch64-linux-gnu")
    set(_neoorgan_emulator_libdir "${NEOORGAN_ARM64_SYSROOT}/usr/lib/aarch64-linux-gnu")
else()
    set(_neoorgan_emulator_prefix "/usr/aarch64-linux-gnu")
    set(_neoorgan_emulator_libdir "/usr/lib/aarch64-linux-gnu")
endif()

# Use a dedicated pkg-config wrapper instead of changing PKG_CONFIG_LIBDIR in
# the environment: JUCE bootstraps some native host tools during configure and
# those must not see the target sysroot.
set(PKG_CONFIG_EXECUTABLE "${CMAKE_CURRENT_LIST_DIR}/aarch64-linux-gnu-pkg-config"
    CACHE FILEPATH "pkg-config wrapper for aarch64" FORCE)

# JUCE guesses the target architecture with try_compile; for a cross build we
# already know it, so avoid the extra compile and any ambiguity.
set(JUCE_TARGET_ARCHITECTURE aarch64 CACHE STRING "JUCE target architecture" FORCE)

# JUCE runs the LV2 manifest helper after building the plugin. When
# cross-compiling, qemu-user-static is needed to execute that aarch64 helper.
find_program(NEOORGAN_QEMU_AARCH64
    NAMES qemu-aarch64-static
    HINTS "${NEOORGAN_ARM64_SYSROOT}/usr/bin")
if(NEOORGAN_QEMU_AARCH64)
    # Keep the C library and libstdc++ coming from a single prefix: mixing two
    # glibc builds under qemu can deadlock inside pthread_create. Additional
    # libraries installed by *-dev:arm64 packages live in the multiarch libdir,
    # so expose that through LD_LIBRARY_PATH instead of a second -L prefix
    # (qemu only honours one -L prefix).
    set(CMAKE_CROSSCOMPILING_EMULATOR
        "${NEOORGAN_QEMU_AARCH64}" "-L" "${_neoorgan_emulator_prefix}"
        "-E" "LD_LIBRARY_PATH=${_neoorgan_emulator_libdir}")
else()
    message(WARNING
        "qemu-aarch64-static was not found. The LV2 manifest step will fail "
        "unless another CMAKE_CROSSCOMPILING_EMULATOR is provided.")
endif()
