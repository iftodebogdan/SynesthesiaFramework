set(VCPKG_BUILD_TYPE release) # only a header
set(FLIP_URL https://raw.githubusercontent.com/NVlabs/flip/6540b718977062a930874cd054e82b866a2e8a70)

vcpkg_download_distfile(FLIP_HEADER
    URLS "${FLIP_URL}/src/cpp/FLIP.h"
    FILENAME "flip-2026-12-09.h"
    SHA512 c0e1a197355dcb06c78892eff457b5ae719645055aacba29cdfd4f9d7106b4720c3f9f79c076075b1a96ba4d321aaf9d98d7c9eeef1070eb9d3f98d9c3693302
)
vcpkg_download_distfile(FLIP_LICENSE
    URLS "${FLIP_URL}/LICENSE"
    FILENAME "flip-2026-12-09-license.txt"
    SHA512 c1eabe6f77464f9f06b4fca6689d40dcd69d879a6ed6e93dab6ce63a5191913a260647ab6ec8b350ae88d479fbd52cc89d51e0b1efa0a5de6ed5476de14c21d1
)

file(INSTALL "${FLIP_HEADER}" DESTINATION "${CURRENT_PACKAGES_DIR}/include" RENAME FLIP.h)
vcpkg_install_copyright(FILE_LIST "${FLIP_LICENSE}")
