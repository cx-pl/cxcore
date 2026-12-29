if(CXCORE_USE_GENERATED_CORE)
    set(_cxcore_generated_dir "${CMAKE_CURRENT_SOURCE_DIR}/.obj")
    if(NOT EXISTS "${_cxcore_generated_dir}/cxcore.c" AND
       EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../.obj/cxcore.c")
        # cxpm keeps generated package output beside source/, while this file is
        # loaded from source/src/.
        set(_cxcore_generated_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../.obj")
    endif()
else()
    # Keep generated package output out of the fallback target without moving
    # or deleting a developer's generated files.
    set(_cxcore_generated_dir "${CMAKE_CURRENT_BINARY_DIR}/generated-core-disabled")
endif()

if(CXCORE_USE_GENERATED_CORE AND EXISTS "${_cxcore_generated_dir}/cxcore.c")
    target_compile_definitions(cxcore PRIVATE CX_USE_GENERATED_CORE)
    target_sources(cxcore
        PRIVATE
            "${_cxcore_generated_dir}/cxcore.h"
            "${_cxcore_generated_dir}/cxcore.c")
else()
    target_sources(cxcore
        PRIVATE
            cxcore.h
            cxcore.c
            cxtext.metadata.c
            cxio.metadata.c
            cxstringbuilder.metadata.c
            cxmemoryarena.metadata.c
            cxthreading.h
            cxthreading.metadata.c)
    if(CXCORE_USE_GENERATED_CORE AND EXISTS "${_cxcore_generated_dir}/cxcore.generated.c")
        target_sources(cxcore PRIVATE
            "${_cxcore_generated_dir}/cxcore.generated.c")
    endif()
endif()

target_include_directories(cxcore
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR})
if(CXCORE_USE_GENERATED_CORE AND EXISTS "${_cxcore_generated_dir}/cxcore.h")
    # Generated clients need the complete public declarations for CX-defined
    # core APIs (including newly added exception properties and constructors).
    target_include_directories(cxcore BEFORE INTERFACE
        "${_cxcore_generated_dir}")
endif()
