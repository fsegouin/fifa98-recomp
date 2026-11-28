cmake_minimum_required(VERSION 3.20)
set(PSXRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/psxrecomp" CACHE PATH
    "Path to psxrecomp")
if(NOT EXISTS "${PSXRECOMP_ROOT}/runtime/runtime.cmake")
    message(FATAL_ERROR
        "PSXRecomp runtime is missing: ${PSXRECOMP_ROOT}/runtime/runtime.cmake\n"
        "This project expects the psxrecomp framework checkout at ${PSXRECOMP_ROOT}.\n"
        "Run: git submodule update --init --recursive\n"
        "If psxrecomp/ is not a submodule, set -DPSXRECOMP_ROOT=<path-to-psxrecomp>.")
endif()

project(FIFA98 LANGUAGES C CXX)

# The recomp-ui submodule is present, so the launcher is built
# (PSX_RECOMP_UI defaults ON). Releases are compiled from generated/ C made
# from the packager's own disc (generated/ is never committed), so a player's
# machine never generates or rebuilds anything.
include("${PSXRECOMP_ROOT}/runtime/runtime.cmake")

# This project's own mod catalog. The FRAMEWORK stages it -- together with its
# builtin psx.* packages -- into <exe-dir>/mods/bundled, and refuses to
# configure if a catalog exists here but is not declared. Shared Internal
# Resolution is included even with a builtin allowlist, enabled at 4x on fresh
# profiles, with 1x..32x choices; do not supply a title-local copy of that id.
# Never copy the catalog by hand: a framework rename of the staged directory
# silently breaks hand-copied catalogs.
set(PSX_PRELOADED_MODS "${CMAKE_CURRENT_SOURCE_DIR}/mods/preloaded")
if(NOT IS_DIRECTORY "${PSX_PRELOADED_MODS}")
    set(PSX_PRELOADED_MODS "NONE")
endif()

psxrecomp_add_game_runtime(psx-runtime
    PRELOADED_MODS_DIR "${PSX_PRELOADED_MODS}"
    WINDOW_TITLE "FIFA98"
    DEFAULT_GAME_CONFIG_PATH "game.toml"
    MAX_PLAYERS 2
    # PGXP hook flavor: sub-pixel vertex precision and perspective-correct
    # textures. Stays off until [video] or the player's PGXP settings arm it.
    PGXP
    APP_ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/psxrecomp.ico"
    # Trusted plugins selected by the packages in mods/preloaded. Keep them
    # ahead of GEN_FULL_GLOB and CODEGEN_SETUP_SOURCES: the wrapper does not
    # parse EXTRAS_SOURCES, so after one of its list arguments these files
    # would join that list and be dropped from builds without recomp-ui.
    EXTRAS_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/fifa98_widescreen_plugin.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/fifa98_backdrop.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/fifa98_scoreboard.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/mods/fifa98_player_cull.c"
    # Game C generated locally from your disc (psxrecomp_cli.py generate); it
    # is gitignored. Configuring with -DPSXRECOMP_REQUIRE_GAME_C=ON makes a
    # checkout without it fail instead of building a setup host.
    GEN_MARKER "generated/SLES_009.14_dispatch.c"
    GEN_FULL_GLOB "generated/SLES_009.14_full_*.c"
    CODEGEN_SETUP_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/codegen_setup.c"
)

# Stage runtime configs next to the exe for direct build/ launches. Only copy
# files that exist, so POST_BUILD never fails when game_options.toml is absent.
foreach(_PSX_RUNTIME_CONFIG game.toml game_options.toml)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_PSX_RUNTIME_CONFIG}")
        add_custom_command(TARGET psx-runtime POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/${_PSX_RUNTIME_CONFIG}"
                "$<TARGET_FILE_DIR:psx-runtime>/${_PSX_RUNTIME_CONFIG}"
            COMMENT "Staging ${_PSX_RUNTIME_CONFIG}"
            VERBATIM)
    endif()
endforeach()
