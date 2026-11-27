# Local flow probe for ufsrvsfu.
#
# One process per peer: the probe walks STUN → DTLS → DTLS-SRTP → RTP and
# classifies every datagram in both directions (see test_client.c). It needs the
# libsrtp v3 API; when that is not installed the server still builds and this
# target is reported as skipped rather than failing the build.

find_package(OpenSSL REQUIRED)
find_path(SRTP3_INCLUDE_DIR NAMES srtp3/srtp.h)
find_library(SRTP3_LIBRARY NAMES srtp3)

if(NOT SRTP3_INCLUDE_DIR OR NOT SRTP3_LIBRARY)
    message(STATUS "sfu_test_client: libsrtp3 (v3 API) not found — flow probe skipped")
    return()
endif()

add_executable(sfu_test_client test_client.c)
target_include_directories(sfu_test_client PRIVATE ${SRTP3_INCLUDE_DIR})
target_link_libraries(sfu_test_client PRIVATE OpenSSL::SSL OpenSSL::Crypto ${SRTP3_LIBRARY})
ufsrv_apply_build_options(sfu_test_client)
