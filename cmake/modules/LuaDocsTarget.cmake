# Initialize the global property to hold C++ source paths (NOT stubs)
set_property(GLOBAL PROPERTY LUA_DOCS_SOURCES "")

function(add_target_to_lua_docs target)
    get_target_property(target_sources ${target} SOURCES)
    get_target_property(target_dir ${target} SOURCE_DIR)

    set(absolute_sources "")
    foreach(src IN LISTS target_sources)
        if(NOT IS_ABSOLUTE "${src}")
            set(src "${target_dir}/${src}")
        endif()
        list(APPEND absolute_sources "${src}")
    endforeach()

    set_property(GLOBAL APPEND PROPERTY LUA_DOCS_SOURCES ${absolute_sources})
endfunction()

find_program(EMMYLUA_DOC_CLI_EXECUTABLE NAMES emmylua_doc_cli)
find_program(MKDOCS_EXECUTABLE NAMES mkdocs)

set(LUA_DOCS_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")

# Creates `target`, which builds the Lua API reference site (HTML, stubs zip and a zip of the
# whole site) into ${CMAKE_BINARY_DIR}/lua_docs. See doc/lua_api/README.md.
function(add_lua_docs_target target)
    get_property(all_sources GLOBAL PROPERTY LUA_DOCS_SOURCES)
    if(NOT all_sources)
        message(STATUS "No sources registered for Lua docs. Skipping target creation.")
        return()
    endif()

    list(REMOVE_DUPLICATES all_sources)

    set(EXTRACTOR_SCRIPT "${LUA_DOCS_REPO_ROOT}/cmake/modules/ExtractLuaDocs.cmake")
    set(STUB_DIR "${CMAKE_BINARY_DIR}/lua_stubs")
    set(SOURCES_LIST_FILE "${CMAKE_BINARY_DIR}/.lua_docs_sources.txt")

    # 1. Filter sources at configure time and write to a list file
    # (prevents exceeding OS command-line character limits)
    file(WRITE "${SOURCES_LIST_FILE}" "")
    set(active_sources "")
    foreach(src IN LISTS all_sources)
        file(STRINGS "${src}" has_lua_docs REGEX "^[ \t]*//-")
        if(has_lua_docs)
            file(APPEND "${SOURCES_LIST_FILE}" "${src}\n")
            list(APPEND active_sources "${src}")
        endif()
    endforeach()

    # 2. Define a single custom command to handle the M:N extraction
    # This guarantees the directory is wiped right before extraction starts.
    set(EXTRACTION_DONE_MARKER "${CMAKE_BINARY_DIR}/.lua_stubs_extracted")
    add_custom_command(
            OUTPUT "${EXTRACTION_DONE_MARKER}"
            # Wipe and recreate the stubs directory
            COMMAND ${CMAKE_COMMAND} -E rm -rf "${STUB_DIR}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${STUB_DIR}"
            # Run the extraction
            COMMAND ${CMAKE_COMMAND}
            -D "SOURCES_LIST_FILE=${SOURCES_LIST_FILE}"
            -D "STUB_DIR=${STUB_DIR}"
            -P "${EXTRACTOR_SCRIPT}"
            # Touch the marker file so CMake knows it succeeded
            COMMAND ${CMAKE_COMMAND} -E touch "${EXTRACTION_DONE_MARKER}"
            DEPENDS ${active_sources} "${EXTRACTOR_SCRIPT}"
            COMMENT "Extracting Lua docs across all sources..."
            VERBATIM
    )

    # 3. Create the final target: stubs -> Markdown -> HTML site, stubs zip and site zip.
    set(missing_tools "")
    if(NOT EMMYLUA_DOC_CLI_EXECUTABLE)
        list(APPEND missing_tools "emmylua_doc_cli (EMMYLUA_DOC_CLI_EXECUTABLE)")
    endif()
    if(NOT MKDOCS_EXECUTABLE)
        list(APPEND missing_tools "mkdocs with mkdocs-material (MKDOCS_EXECUTABLE)")
    endif()

    if(NOT missing_tools)
        if(NOT SLIC3R_VERSION)
            message(FATAL_ERROR "add_lua_docs_target: SLIC3R_VERSION is not set.")
        endif()
        add_custom_target("${target}"
                COMMAND ${CMAKE_COMMAND}
                -D "STUB_DIR=${STUB_DIR}"
                -D "WORK_DIR=${CMAKE_BINARY_DIR}/lua_docs/work"
                -D "OUTPUT_DIR=${CMAKE_BINARY_DIR}/lua_docs"
                -D "VERSION=${SLIC3R_VERSION}"
                -D "DOCS_SRC_DIR=${LUA_DOCS_REPO_ROOT}/doc/lua_api"
                -D "GETTING_STARTED=${LUA_DOCS_REPO_ROOT}/doc/Plugin_API.md"
                -D "LOGO=${LUA_DOCS_REPO_ROOT}/resources/icons/PrusaSlicer.svg"
                -D "EMMYLUA_DOC_CLI=${EMMYLUA_DOC_CLI_EXECUTABLE}"
                -D "MKDOCS=${MKDOCS_EXECUTABLE}"
                -P "${LUA_DOCS_REPO_ROOT}/cmake/modules/BuildLuaDocsSite.cmake"
                # Depend on the marker instead of individual stub files
                DEPENDS "${EXTRACTION_DONE_MARKER}"
                COMMENT "Building Lua API reference site from updated stubs..."
                VERBATIM
        )
    else()
        list(JOIN missing_tools ", " missing_tools_text)
        add_custom_target("${target}"
                COMMAND ${CMAKE_COMMAND} -E echo "Cannot build Lua API docs, not found: ${missing_tools_text}."
                COMMAND ${CMAKE_COMMAND} -E echo "See doc/lua_api/README.md."
                COMMAND ${CMAKE_COMMAND} -E false
                VERBATIM
        )
        message(STATUS "Lua API docs: missing ${missing_tools_text}; '${target}' will fail when built.")
    endif()
endfunction()
