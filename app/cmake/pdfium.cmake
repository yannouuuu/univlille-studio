# Telechargement et mise en cache des binaires precompiles PDFium (chromium/8179)

set(ULILLE_PDFIUM_TAG "chromium/8179")
set(ULILLE_PDFIUM_CACHE_VER "chromium-8179")

if(APPLE AND CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
  set(ULILLE_PDFIUM_ARCHIVE "pdfium-mac-arm64.tgz")
  set(ULILLE_PDFIUM_LIB_REL "lib/libpdfium.dylib")
  set(ULILLE_PDFIUM_LIB_NAME "libpdfium.dylib")
elseif(WIN32)
  set(ULILLE_PDFIUM_ARCHIVE "pdfium-win-x64.tgz")
  set(ULILLE_PDFIUM_LIB_REL "bin/pdfium.dll")
  set(ULILLE_PDFIUM_LIB_NAME "pdfium.dll")
elseif(UNIX AND NOT APPLE)
  set(ULILLE_PDFIUM_ARCHIVE "pdfium-linux-x64.tgz")
  set(ULILLE_PDFIUM_LIB_REL "lib/libpdfium.so")
  set(ULILLE_PDFIUM_LIB_NAME "libpdfium.so")
else()
  set(ULILLE_PDFIUM_ARCHIVE "")
endif()

function(ulille_attach_pdfium target)
  if(NOT ULILLE_PDFIUM_ARCHIVE)
    return()
  endif()

  if(DEFINED ENV{ULILLE_PDFIUM_DIR} AND EXISTS "$ENV{ULILLE_PDFIUM_DIR}/${ULILLE_PDFIUM_LIB_REL}")
    set(pdfium_dir "$ENV{ULILLE_PDFIUM_DIR}")
  else()
    if(DEFINED ENV{XDG_CACHE_HOME})
      set(cache_root "$ENV{XDG_CACHE_HOME}/ulille-studio/pdfium/${ULILLE_PDFIUM_CACHE_VER}")
    elseif(DEFINED ENV{HOME})
      set(cache_root "$ENV{HOME}/.cache/ulille-studio/pdfium/${ULILLE_PDFIUM_CACHE_VER}")
    else()
      set(cache_root "${CMAKE_BINARY_DIR}/_deps/pdfium/${ULILLE_PDFIUM_CACHE_VER}")
    endif()

    string(REPLACE ".tgz" "" arch_dir "${ULILLE_PDFIUM_ARCHIVE}")
    set(pdfium_dir "${cache_root}/${arch_dir}")
    set(archive_path "${cache_root}/${ULILLE_PDFIUM_ARCHIVE}")
    set(lib_path "${pdfium_dir}/${ULILLE_PDFIUM_LIB_REL}")

    if(NOT EXISTS "${lib_path}")
      file(MAKE_DIRECTORY "${pdfium_dir}")
      set(url "https://github.com/bblanchon/pdfium-binaries/releases/download/chromium%2F8179/${ULILLE_PDFIUM_ARCHIVE}")
      message(STATUS "ULille Studio: telechargement de PDFium (${ULILLE_PDFIUM_ARCHIVE})...")
      file(DOWNLOAD "${url}" "${archive_path}.part"
        STATUS dl_status
        TLS_VERIFY ON
        TIMEOUT 120)
      list(GET dl_status 0 dl_code)
      list(GET dl_status 1 dl_msg)
      if(NOT dl_code EQUAL 0)
        file(REMOVE "${archive_path}.part")
        message(WARNING "ULille Studio: impossible de telecharger PDFium (${dl_msg}). L'application demarrera sans apercu PDFium.")
        return()
      endif()
      file(RENAME "${archive_path}.part" "${archive_path}")
      execute_process(
        COMMAND ${CMAKE_COMMAND} -E tar xzf "${archive_path}"
        WORKING_DIRECTORY "${pdfium_dir}"
        RESULT_VARIABLE tar_rc)
      if(NOT tar_rc EQUAL 0 OR NOT EXISTS "${lib_path}")
        message(WARNING "ULille Studio: extraction PDFium echouee.")
        return()
      endif()
    endif()
  endif()

  set(src_lib "${pdfium_dir}/${ULILLE_PDFIUM_LIB_REL}")
  if(EXISTS "${src_lib}")
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${src_lib}" "$<TARGET_FILE_DIR:${target}>/${ULILLE_PDFIUM_LIB_NAME}"
      COMMENT "Copie de ${ULILLE_PDFIUM_LIB_NAME} a cote de ${target}")
  endif()
endfunction()
