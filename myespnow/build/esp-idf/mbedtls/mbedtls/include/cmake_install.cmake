# Install script for directory: /home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/usr/local")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "TRUE")
endif()

# Set default install directory permissions.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/home/prakash/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20241119/xtensa-esp-elf/bin/xtensa-esp32-elf-objdump")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/mbedtls" TYPE FILE PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ FILES
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/aes.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/aria.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/asn1.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/asn1write.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/base64.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/bignum.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/block_cipher.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/build_info.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/camellia.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ccm.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/chacha20.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/chachapoly.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/check_config.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/cipher.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/cmac.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/compat-2.x.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/config_adjust_legacy_crypto.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/config_adjust_legacy_from_psa.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/config_adjust_psa_from_legacy.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/config_adjust_psa_superset_legacy.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/config_adjust_ssl.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/config_adjust_x509.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/config_psa.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/constant_time.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ctr_drbg.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/debug.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/des.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/dhm.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ecdh.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ecdsa.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ecjpake.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ecp.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/entropy.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/error.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/gcm.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/hkdf.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/hmac_drbg.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/lms.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/mbedtls_config.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/md.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/md5.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/memory_buffer_alloc.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/net_sockets.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/nist_kw.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/oid.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/pem.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/pk.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/pkcs12.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/pkcs5.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/pkcs7.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/platform.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/platform_time.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/platform_util.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/poly1305.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/private_access.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/psa_util.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ripemd160.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/rsa.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/sha1.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/sha256.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/sha3.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/sha512.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ssl.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ssl_cache.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ssl_ciphersuites.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ssl_cookie.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/ssl_ticket.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/threading.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/timing.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/version.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/x509.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/x509_crl.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/x509_crt.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/mbedtls/x509_csr.h"
    )
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/psa" TYPE FILE PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ FILES
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/build_info.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_adjust_auto_enabled.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_adjust_config_dependencies.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_adjust_config_key_pair_types.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_adjust_config_synonyms.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_builtin_composites.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_builtin_key_derivation.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_builtin_primitives.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_compat.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_config.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_driver_common.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_driver_contexts_composites.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_driver_contexts_key_derivation.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_driver_contexts_primitives.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_extra.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_legacy.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_platform.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_se_driver.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_sizes.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_struct.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_types.h"
    "/home/prakash/esp-idf/esp-idf/components/mbedtls/mbedtls/include/psa/crypto_values.h"
    )
endif()

