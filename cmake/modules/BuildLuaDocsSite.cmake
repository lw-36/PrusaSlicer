# Builds the Lua API reference site from extracted Lua stubs. Run in script mode (-P).
#
# Expects via -D:
#   STUB_DIR          directory with the extracted .lua stubs
#   WORK_DIR          scratch directory (wiped on every run)
#   OUTPUT_DIR        parent directory of the resulting site directory and zip
#   VERSION           version string used in file names (e.g. 3.0.0-beta1)
#   DOCS_SRC_DIR      doc/lua_api in the source tree
#   GETTING_STARTED   doc/Plugin_API.md in the source tree
#   LOGO              PrusaSlicer.svg shown on the Getting started page
#   EMMYLUA_DOC_CLI   emmylua_doc_cli executable
#   MKDOCS            mkdocs executable (with mkdocs-material installed)

foreach(var STUB_DIR WORK_DIR OUTPUT_DIR VERSION DOCS_SRC_DIR GETTING_STARTED LOGO EMMYLUA_DOC_CLI MKDOCS)
    if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
        message(FATAL_ERROR "BuildLuaDocsSite.cmake: ${var} is not set.")
    endif()
endforeach()

function(run_checked)
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE res)
    if(NOT res EQUAL 0)
        list(JOIN ARGN " " cmd)
        message(FATAL_ERROR "Command failed (${res}): ${cmd}")
    endif()
endfunction()

set(site_name "PrusaSlicer-LuaApiReference-${VERSION}")
set(site_dir "${OUTPUT_DIR}/${site_name}")
set(site_zip "${OUTPUT_DIR}/${site_name}.zip")
set(stubs_zip_name "prusa-slicer-lua-api-stubs-${VERSION}.zip")
set(mixin_docs "${WORK_DIR}/mixin/docs")
set(mkdocs_dir "${WORK_DIR}/mkdocs")

file(REMOVE_RECURSE "${WORK_DIR}" "${site_dir}" "${site_zip}")
file(MAKE_DIRECTORY "${mixin_docs}")

# 1. Stubs archive for IDE autocompletion; mkdocs copies it to the site root.
file(GLOB stub_files RELATIVE "${STUB_DIR}" "${STUB_DIR}/*.lua")
if(NOT stub_files)
    message(FATAL_ERROR "No Lua stubs found in ${STUB_DIR}.")
endif()
list(SORT stub_files)
run_checked("${CMAKE_COMMAND}" -E chdir "${STUB_DIR}"
    "${CMAKE_COMMAND}" -E tar cf "${mixin_docs}/${stubs_zip_name}" --format=zip -- ${stub_files})

# 2. Hand-written pages, merged into the generated Markdown via --mixin.
file(READ "${GETTING_STARTED}" getting_started)
string(REPLACE "\r\n" "\n" getting_started "${getting_started}")
string(FIND "${getting_started}" "\n" first_eol)
if(first_eol LESS 0)
    message(FATAL_ERROR "${GETTING_STARTED} has no title line.")
endif()
string(SUBSTRING "${getting_started}" 0 ${first_eol} title_line)
string(SUBSTRING "${getting_started}" ${first_eol} -1 body)
file(WRITE "${mixin_docs}/01-Getting_started.md"
    "${title_line}\n\n<img align=\"left\" alt=\"Prusa Slicer Logo\" src=\"../PrusaSlicer.svg\" style=\"max-width:96px;\" />\n${body}")

set(LUA_DOCS_STUBS_ZIP "${stubs_zip_name}")
configure_file("${DOCS_SRC_DIR}/pages/02-Configuring_IDE.md.in" "${mixin_docs}/02-Configuring_IDE.md" @ONLY)
file(COPY "${LOGO}" DESTINATION "${mixin_docs}")

# 3. Stubs -> mkdocs project (Markdown + mkdocs.yml).
run_checked("${EMMYLUA_DOC_CLI}" "${STUB_DIR}"
    --output-format markdown
    --output "${mkdocs_dir}"
    --site-name "Slicer Lua API Documentation"
    --override-template "${DOCS_SRC_DIR}/templates"
    --mixin "${WORK_DIR}/mixin")

# 4. mkdocs project -> static HTML site.
run_checked("${MKDOCS}" build --strict --quiet
    --config-file "${mkdocs_dir}/mkdocs.yml"
    --site-dir "${site_dir}")
file(COPY "${DOCS_SRC_DIR}/package/README.md" DESTINATION "${site_dir}")

# 5. Distributable archive with the site directory at its root.
run_checked("${CMAKE_COMMAND}" -E chdir "${OUTPUT_DIR}"
    "${CMAKE_COMMAND}" -E tar cf "${site_zip}" --format=zip -- "${site_name}")

message(STATUS "Lua API reference site: ${site_dir}")
message(STATUS "Lua API reference archive: ${site_zip}")
