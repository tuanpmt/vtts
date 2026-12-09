# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# vtts runtime as an ESP-IDF component. Add the parent folder to the project's component search path:
#   set(EXTRA_COMPONENT_DIRS "<vtts>/runtime/esp-idf")
# and REQUIRE or PRIV_REQUIRE "vtts". Options in Kconfig (menu "vtts"). What is compiled:
# - runtime/src: model loader, streaming synthesis, reference C kernels, text front-end (vi + en always;
#   the optional languages of CONFIG_VTTS_LANGS, every other module compiles to an empty unit)
# - the SIMD kernels of the target: ports/esp32s3 on the ESP32-S3, ports/esp32p4 on the ESP32-P4 and
#   ESP32-S31 (same PIE unit); other targets use the weak reference kernels
# - ports/freertos (two-core vtts_par_run) with CONFIG_VTTS_TWO_CORE, vtts_resample.c with CONFIG_VTTS_RESAMPLER
set(RT "${CMAKE_CURRENT_LIST_DIR}/../..")

# The optional languages and their VTTS_ENABLE_<L> switches. Source of truth: runtime/include/vtts_langs.h;
# keep this list (and the codes in Kconfig's VTTS_LANGS help) in sync with it when a language is added.
set(VTTS_ALL_LANGS ZH KO JA HI TH ES ID PT FR DE IT TR RU PL AR FI EL MS TL SW NL SV NO DA LO KM MY)

set(srcs
    "${RT}/src/vtts_model.c" "${RT}/src/vtts_synth.c" "${RT}/src/vtts_kernels_ref.c" "${RT}/src/vtts_lex.c"
    "${RT}/src/vtts_text.c" "${RT}/src/vtts_text_en.c" "${RT}/src/vtts_text_zh.c" "${RT}/src/vtts_text_ko.c"
    "${RT}/src/vtts_text_hi.c" "${RT}/src/vtts_text_ja.c" "${RT}/src/vtts_text_lt.c" "${RT}/src/vtts_text_th.c"
    "${RT}/src/vtts_text_fr.c" "${RT}/src/vtts_text_de.c" "${RT}/src/vtts_text_it.c" "${RT}/src/vtts_text_tr.c"
    "${RT}/src/vtts_re.c" "${RT}/src/vtts_text_ru.c" "${RT}/src/vtts_text_pl.c" "${RT}/src/vtts_text_ar.c"
    "${RT}/src/vtts_text_fi.c" "${RT}/src/vtts_text_el.c" "${RT}/src/vtts_text_tl.c" "${RT}/src/vtts_text_sw.c"
    "${RT}/src/vtts_text_nx.c" "${RT}/src/vtts_text_nx_nl.c" "${RT}/src/vtts_text_nx_sc.c"
    "${RT}/src/vtts_text_da.c" "${RT}/src/vtts_text_lo.c" "${RT}/src/vtts_text_nsp.c" "${RT}/src/vtts_text_km.c"
    "${RT}/src/vtts_text_my.c")
# Sentence splitter: compiled when the runtime has it, so this component builds before and after it is added
if(EXISTS "${RT}/src/vtts_text_split.c")
    list(APPEND srcs "${RT}/src/vtts_text_split.c")
endif()
set(incs "${RT}/include")
if(IDF_TARGET STREQUAL "esp32s3")
    list(APPEND srcs "${RT}/ports/esp32s3/vtts_port_s3.c")
elseif(IDF_TARGET STREQUAL "esp32p4" OR IDF_TARGET STREQUAL "esp32s31")
    list(APPEND srcs "${RT}/ports/esp32p4/vtts_port_p4.c")
endif()
if(CONFIG_VTTS_TWO_CORE)
    list(APPEND srcs "${RT}/ports/freertos/vtts_par_freertos.c")
    list(APPEND incs "${RT}/ports/freertos")
endif()
if(CONFIG_VTTS_RESAMPLER)
    list(APPEND srcs "${RT}/src/vtts_resample.c")
endif()

# WHOLE_ARCHIVE: the strong SIMD kernels and vtts_par_run must win over the weak reference ones of
# vtts_kernels_ref.c, which the archive search order alone does not guarantee
idf_component_register(
    SRCS ${srcs}
    INCLUDE_DIRS ${incs}
    PRIV_INCLUDE_DIRS "${RT}/src"
    PRIV_REQUIRES esp_timer freertos heap
    LDFRAGMENTS "linker.lf"
    WHOLE_ARCHIVE)

# CONFIG_VTTS_LANGS: "" (vi + en only), "all", or a list such as "zh ja"
string(TOUPPER "${CONFIG_VTTS_LANGS}" langs)
string(REPLACE "," " " langs "${langs}")
separate_arguments(langs)
if(langs STREQUAL "ALL")
    set(langs ${VTTS_ALL_LANGS})
endif()
set(lang_defs "")
foreach(l ${VTTS_ALL_LANGS})
    if(l IN_LIST langs)
        list(APPEND lang_defs "-DVTTS_ENABLE_${l}=1")
    else()
        list(APPEND lang_defs "-DVTTS_ENABLE_${l}=0")
    endif()
endforeach()
foreach(l ${langs})
    if(NOT l IN_LIST VTTS_ALL_LANGS)
        message(FATAL_ERROR "vtts: unknown language '${l}' in CONFIG_VTTS_LANGS (known: ${VTTS_ALL_LANGS})")
    endif()
endforeach()

# Tuning of the vtts firmware; -O2 for this component whatever the project's optimization level
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -fno-math-errno -Wno-unused-function ${lang_defs}
                       -DVTTS_BLOCK=64 -DVTTS_HEAD_BLOCK=16 -DVTTS_STREAM_STEP=64)
# Users of vtts_langs.h see the same language switches
target_compile_definitions(${COMPONENT_LIB} INTERFACE ${lang_defs})
# The text front-end runs once per sentence, not in the synthesis loop: -Os saves flash without
# changing the real-time factor. The source option comes after the target's -O2, so it wins.
if(CONFIG_VTTS_FRONTEND_OS)
    set(text_srcs ${srcs})
    list(FILTER text_srcs INCLUDE REGEX "/src/vtts_(text[a-z_]*|lex|re)\\.c$")
    set_source_files_properties(${text_srcs} PROPERTIES COMPILE_OPTIONS "-Os")
endif()
