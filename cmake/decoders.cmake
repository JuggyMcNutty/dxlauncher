# The decoders core/decode.c unpacks GOG's installer with (core/installer.h):
# the LZMA SDK's LZMA and LZMA2 decoders, which their author has put in the
# public domain, and zlib's inflate, under the zlib licence; always built
# here, never the system's, from the archives cmake/deps.lock pins, fetched
# into DXL_DEPS_SRC beforehand (deps/cache/src), as the static libraries
# dxl_lzma and dxl_zlib. zlib's names carry its z_ prefix (Z_PREFIX, defined
# for all that include its zlib.h), so that a system libz another library
# loads never takes their place, nor they its. Third-party code: its own
# warnings are not shown (-w).

# name's archive, by its line of cmake/deps.lock (read here, as
# cmake/sqlite.cmake reads SQLite's, whatever DXL_PORT_DEPS is), checked by
# its SHA256 and unpacked once a version: the folder it is unpacked in, into
# out, and its version, into out_VERSION.
function(dxl_unpack name out)
    file(STRINGS "${DXL_ROOT}/cmake/deps.lock" line REGEX "^${name}[ \t]")
    if(NOT line)
        message(FATAL_ERROR "no ${name} in cmake/deps.lock")
    endif()
    string(REGEX REPLACE "[ \t]+" ";" words "${line}")
    list(GET words 1 dep_version)
    list(GET words 2 leaf)
    list(GET words 3 dep_sha256)
    set(dep_file "${DXL_DEPS_SRC}/${leaf}")
    if(NOT EXISTS "${dep_file}")
        message(FATAL_ERROR "no ${dep_file} -- Port Ex Machina's scripts/dx.sh deps ${DXL_PORT} fetches it")
    endif()
    file(SHA256 "${dep_file}" got)
    if(NOT got STREQUAL dep_sha256)
        message(FATAL_ERROR "${dep_file} is not the one cmake/deps.lock pins (SHA256 ${dep_sha256})")
    endif()
    set(dir "${CMAKE_BINARY_DIR}/deps/dep_${name}-prefix/src/${leaf}.d")
    if(NOT EXISTS "${dir}/.unpacked")
        file(REMOVE_RECURSE "${dir}")
        file(MAKE_DIRECTORY "${dir}")
        execute_process(COMMAND ${CMAKE_COMMAND} -E tar xf "${dep_file}" WORKING_DIRECTORY "${dir}"
                        RESULT_VARIABLE rc)
        if(NOT rc EQUAL 0)
            message(FATAL_ERROR "${dep_file} did not unpack")
        endif()
        file(TOUCH "${dir}/.unpacked")
    endif()
    message(STATUS "dxl: ${name} ${dep_version}, built here from cmake/deps.lock's ${leaf}")
    set(${out} "${dir}" PARENT_SCOPE)
    set(${out}_VERSION "${dep_version}" PARENT_SCOPE)
endfunction()

# The LZMA SDK: its archive's C folder, LzmaDec.c and Lzma2Dec.c alone.
dxl_unpack(lzma_sdk dxl_lzma_dir)
add_library(dxl_lzma STATIC "${dxl_lzma_dir}/C/LzmaDec.c" "${dxl_lzma_dir}/C/Lzma2Dec.c")
target_include_directories(dxl_lzma SYSTEM PUBLIC "${dxl_lzma_dir}/C")
target_compile_options(dxl_lzma PRIVATE -w)

# zlib: inflate and what it needs, nothing that writes.
dxl_unpack(zlib dxl_zlib_dir)
set(dxl_zlib_src "${dxl_zlib_dir}/zlib-${dxl_zlib_dir_VERSION}")
add_library(dxl_zlib STATIC "${dxl_zlib_src}/adler32.c" "${dxl_zlib_src}/crc32.c" "${dxl_zlib_src}/inffast.c"
                            "${dxl_zlib_src}/inflate.c" "${dxl_zlib_src}/inftrees.c" "${dxl_zlib_src}/zutil.c")
target_include_directories(dxl_zlib SYSTEM PUBLIC "${dxl_zlib_src}")
target_compile_definitions(dxl_zlib PUBLIC Z_PREFIX)
target_compile_options(dxl_zlib PRIVATE -w)
