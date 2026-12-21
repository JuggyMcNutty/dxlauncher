# The host's, and Windows' under Wine but for POSIX's own (below). Nothing
# here needs a display but test_ui_scripts, which runs on the desktop's and
# is skipped without one: the UI's other tests draw with SDL's software
# renderer on a surface.
set(DXL_FIXTURES "${CMAKE_CURRENT_SOURCE_DIR}/fixtures")

# On Windows, each test with the programs' manifest: the UTF-8 code page
# their paths need (ports/windows-x86_64/win32/test.rc).
function(dxl_test name)
    add_executable(${name} ${name}.c ${DXL_PORT_TEST_SOURCES})
    target_link_libraries(${name} PRIVATE dxl_core)
    target_include_directories(${name} PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(${name} PRIVATE DXL_FIXTURES="${DXL_FIXTURES}")
    add_test(NAME ${name} COMMAND ${name})
    # 77: a test, or a part of one (test.h's SKIP_PART), this machine cannot
    # run: a skip ctest shows, never a pass
    set_tests_properties(${name} PROPERTIES SKIP_RETURN_CODE 77)
endfunction()

dxl_test(test_ini)
dxl_test(test_cmdline)
dxl_test(test_policy)
dxl_test(test_argv)
dxl_test(test_config)
dxl_test(test_runtime)
dxl_test(test_json)
dxl_test(test_engine_settings)
dxl_test(test_renderers)
dxl_test(test_bindings)
dxl_test(test_gamedb)
dxl_test(test_install)
dxl_test(test_profile)
target_link_libraries(test_profile PRIVATE dxl_app)
dxl_test(test_engine_args)
dxl_test(test_lastrun)
dxl_test(test_vdf)
dxl_test(test_bigscreen)
dxl_test(test_gamespy)
dxl_test(test_servers)
dxl_test(test_mods)
dxl_test(test_advice)
dxl_test(test_keys)
dxl_test(test_engine_sections)
dxl_test(test_settings)
dxl_test(test_padcurve)
dxl_test(test_padmap)
target_link_libraries(test_padmap PRIVATE dxl_ui)
dxl_test(test_shell_pick)
target_link_libraries(test_shell_pick PRIVATE dxl_screens)
dxl_test(test_shell_unpack)
target_link_libraries(test_shell_unpack PRIVATE dxl_screens)
dxl_test(test_shell_choose)
target_link_libraries(test_shell_choose PRIVATE dxl_screens)
target_compile_definitions(test_shell_choose PRIVATE DXL_STUB_ENGINE="$<TARGET_FILE:stub_engine>")
add_dependencies(test_shell_choose stub_engine)
dxl_test(test_shell_mods)
target_link_libraries(test_shell_mods PRIVATE dxl_screens)
target_compile_definitions(test_shell_mods PRIVATE DXL_STUB_ENGINE="$<TARGET_FILE:stub_engine>")
add_dependencies(test_shell_mods stub_engine)
dxl_test(test_shell_browse)
dxl_test(test_shell_cuts)
target_link_libraries(test_shell_cuts PRIVATE dxl_screens)
target_link_libraries(test_shell_browse PRIVATE dxl_screens)
dxl_test(test_shell_folders)
target_link_libraries(test_shell_folders PRIVATE dxl_screens)
dxl_test(test_shell_make)
target_link_libraries(test_shell_make PRIVATE dxl_screens)
dxl_test(test_shell_profiles)
target_link_libraries(test_shell_profiles PRIVATE dxl_screens)
dxl_test(test_upkg)
dxl_test(test_saves)
# GOG's installer read and unpacked (core/inno.h, core/installer.h), on
# installers tests/inno_writer.h writes; then on real ones: Inno Setup's own,
# one of each layout read and 6.4's, refused (cmake/deps.lock pins them;
# skipped where they were not fetched), and GOG's of Deus Ex, the player's
# own, put in deps/cache/installers (skipped where none is).
dxl_test(test_decode)
dxl_test(test_inno)
target_compile_definitions(test_inno PRIVATE DXL_INNO_CORPUS="${DXL_DEPS_SRC}")
add_test(NAME test_inno_corpus COMMAND test_inno --corpus)
set_tests_properties(test_inno_corpus PROPERTIES SKIP_RETURN_CODE 77)
dxl_test(test_installer)
target_compile_definitions(test_installer PRIVATE DXL_GOG_INSTALLERS="${DXL_ROOT}/reference")
add_test(NAME test_installer_gog COMMAND test_installer --gog)
set_tests_properties(test_installer_gog PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 1200)
target_compile_definitions(test_settings PRIVATE DXL_ES_DEFAULTS="${DXL_ROOT}/data/engine-settings.json.default")
# DXController's option and start, and the patches, on made-up files.
dxl_test(test_dxcontroller)
target_compile_definitions(test_dxcontroller PRIVATE DXL_ES_DEFAULTS="${DXL_ROOT}/data/engine-settings.json.default")
# Again as the ports where it is always on build it (xbox360, android): its
# multiplayer layout on the engine's own pad, src/core/dxcontroller.c with
# the test, on its own (bugs.md ENG.74)
add_executable(test_dxcontroller_always test_dxcontroller.c "${DXL_ROOT}/src/core/dxcontroller.c")
target_link_libraries(test_dxcontroller_always PRIVATE dxl_core)
target_include_directories(test_dxcontroller_always PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(test_dxcontroller_always PRIVATE DXL_FIXTURES="${DXL_FIXTURES}" DXL_DXC_ALWAYS
                           DXL_ES_DEFAULTS="${DXL_ROOT}/data/engine-settings.json.default")
add_test(NAME test_dxcontroller_always COMMAND test_dxcontroller_always)
target_compile_definitions(test_renderers PRIVATE DXL_RENDERERS="${DXL_ROOT}/data/renderers.ini")

find_package(Threads REQUIRED)

# The UI kit: focus and navigation, text, input from the keyboard, the
# mouse and virtual pads.
foreach(name test_ui_focus test_ui_text test_ui_input test_ui_controls)
    dxl_test(${name})
    target_link_libraries(${name} PRIVATE dxl_ui)
    target_compile_definitions(${name} PRIVATE DXL_FONTS="${DXL_ROOT}/data/fonts")
endforeach()
# The window's sound, on SDL's dummy output; the install's title music when
# gamefiles/ has one.
dxl_test(test_ui_audio)
target_link_libraries(test_ui_audio PRIVATE dxl_ui)
dxl_test(test_ui_thumbs)
target_link_libraries(test_ui_thumbs PRIVATE dxl_ui)
target_compile_definitions(test_ui_audio PRIVATE DXL_GAMEFILES="${DXL_ROOT}/gamefiles/System")

# Every page at every size and with every device, without a diagnostic
# (tools/shots.c): a test for each size, so they run side by side. 3840x2160
# at 2 px a dp lays out as 1920x1080 at 1, every device's but the keyboard's
# the same pages again at four times the pixels: its keyboard's alone.
foreach(size 1280x720- 1280x800- 1920x1080- 2560x1440 3840x2160+keyboard 960x600- 1920x1080big 1280x800big)
    string(REPLACE "-" "" name "${size}")
    string(REPLACE "+keyboard" "" name "${name}")
    add_test(NAME test_ui_shots_${name} COMMAND dxl-shots --only=${size})
endforeach()

# The server browser against a master and servers of its own on 127.0.0.1.
dxl_test(test_browser)
target_link_libraries(test_browser PRIVATE dxl_app Threads::Threads)
# dxl-cli's listing of them, src/cli_main.c built in.
dxl_test(test_cli)
target_link_libraries(test_cli PRIVATE dxl_app Threads::Threads)

# The processes the launcher starts and the game's run, with a stand-in for
# the engine (stub_engine.c) in its place.
add_executable(stub_engine stub_engine.c ${DXL_PORT_TEST_SOURCES})
if(WIN32)
    target_link_libraries(stub_engine PRIVATE shell32)
endif()
foreach(name test_process test_play)
    dxl_test(${name})
    target_link_libraries(${name} PRIVATE dxl_app Threads::Threads)
    target_compile_definitions(${name} PRIVATE DXL_STUB_ENGINE="$<TARGET_FILE:stub_engine>")
    add_dependencies(${name} stub_engine)
endforeach()
# The console's code page after dxl-cli has run on it.
target_compile_definitions(test_process PRIVATE DXL_CLI="$<TARGET_FILE:dxl-cli>")
add_dependencies(test_process dxl-cli)

# The same checks against the real game files, which this repository does not
# carry: skipped unless gamefiles/ holds an install.
dxl_test(test_gamefiles)
target_link_libraries(test_gamefiles PRIVATE dxl_app)
target_compile_definitions(test_gamefiles PRIVATE DXL_GAMEFILES="${DXL_ROOT}/gamefiles/System"
                           DXL_STUB_ENGINE="$<TARGET_FILE:stub_engine>"
                           DXL_DXC_PATCH_FILE="${DXL_ROOT}/data/dxcontroller/DeusEx-v1.6.1.dxlpatch")
add_dependencies(test_gamefiles stub_engine)
# On Windows a launcher of its own, ended alone while its game plays.
if(WIN32)
    target_compile_definitions(test_gamefiles PRIVATE DXL_CLI="$<TARGET_FILE:dxl-cli>")
    add_dependencies(test_gamefiles dxl-cli)
endif()
set_tests_properties(test_gamefiles PROPERTIES SKIP_RETURN_CODE 77)
# The install's own saves, a test of their own: skipped where it has none.
add_test(NAME test_gamefiles_saves COMMAND test_gamefiles --saves)
set_tests_properties(test_gamefiles_saves PROPERTIES SKIP_RETURN_CODE 77)

# Windows' own: the Known Folders, the finder's Windows places, the Start
# menu's entry and deusex://, the Recycle Bin, the hand-over's pipe.
if(WIN32)
    dxl_test(test_folders_win32)
    dxl_test(test_finder_win32)
    dxl_test(test_desktop_win32)
    target_link_libraries(test_desktop_win32 PRIVATE dxl_platform)
    dxl_test(test_trash_win32)
    target_link_libraries(test_trash_win32 PRIVATE dxl_platform)
    dxl_test(test_instance_win32)
    return()
endif()

# POSIX's own: the XDG folders, the finder's Linux places, the desktop entry
# and the trash as freedesktop.org has them, and the UI's scripts on the
# desktop's display.
dxl_test(test_xdg)
dxl_test(test_finder)
dxl_test(test_desktop)
target_link_libraries(test_desktop PRIVATE dxl_platform)
target_compile_definitions(test_desktop PRIVATE DXL_DATA="${DXL_ROOT}/data")
# The links' handler in the MimeType cache: skipped where the desktop has no
# update-desktop-database.
add_test(NAME test_desktop_mime_cache COMMAND test_desktop --mime-cache)
set_tests_properties(test_desktop_mime_cache PROPERTIES SKIP_RETURN_CODE 77)
dxl_test(test_trash)
target_link_libraries(test_trash PRIVATE dxl_app)
# The Windows programs' icon file, the drawing as it stands (tools/icon.c
# makes it again).
dxl_test(test_icon)
target_link_libraries(test_icon PRIVATE dxl_ui)
target_compile_definitions(test_icon PRIVATE DXL_ICO_FILE="${DXL_ROOT}/ports/windows-x86_64/win32/DXLauncher.ico")

# The window through its own loop, scripts of input (tests/ui/) driving it,
# the stub engine in the engine's place: headless, on gamefiles/'s install
# or a stand-in of tests/fixtures/install/ where it has none.
dxl_test(test_ui_scripts)
target_compile_definitions(test_ui_scripts PRIVATE
    DXL_LAUNCHER="$<TARGET_FILE:deusex-launcher>" DXL_CLI="$<TARGET_FILE:dxl-cli>"
    DXL_STUB_ENGINE="$<TARGET_FILE:stub_engine>" DXL_DATA="${DXL_ROOT}/data"
    DXL_UI_SCRIPTS="${CMAKE_CURRENT_SOURCE_DIR}/ui" DXL_GAME="${DXL_ROOT}/gamefiles")
target_link_libraries(test_ui_scripts PRIVATE Threads::Threads)
add_dependencies(test_ui_scripts deusex-launcher dxl-cli stub_engine)
# Its tests in groups, each a ctest test of its own, so ctest runs them side
# by side, each in scratch folders of its own; the script's run takes no
# input but the script's (bugs.md X.22). The big screen's group alone holds
# the screen whole: no other group's window beside it.
set(DXL_UI_GROUPS
    "pads:test_remap_pad,test_pad_test"
    "padwizard:test_padwizard_pad_only"
    "multiplayer:test_multiplayer"
    "big:test_big_screen"
    "settings:test_settings_roundtrip,test_settings_kept,test_defaults_wait,test_graphics_then_home"
    "first:test_first_run,test_make_waits,test_unpack,test_unpack_given"
    "play:test_recovery,test_play_refused,test_engine_and_game,test_continue"
    "pages:test_profiles,test_mods,test_saves_page,test_shots_page")
set(dxl_ui_all "")
foreach(group IN LISTS DXL_UI_GROUPS)
    string(REPLACE ":" ";" parts "${group}")
    list(GET parts 0 gname)
    list(GET parts 1 gtests)
    string(REPLACE "," ";" gtests "${gtests}")
    list(APPEND dxl_ui_all ${gtests})
    add_test(NAME test_ui_scripts_${gname} COMMAND test_ui_scripts ${gtests})
    set_tests_properties(test_ui_scripts_${gname} PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 300
                         LABELS "ui")
endforeach()
set_tests_properties(test_ui_scripts_big PROPERTIES RESOURCE_LOCK dxl_screen)
# The ctest test of every one at once: none, but this one's list kept whole
# against main's (a group forgotten is a test never run).
set(dxl_ui_once ${dxl_ui_all})
list(REMOVE_DUPLICATES dxl_ui_once)
if(NOT dxl_ui_once STREQUAL dxl_ui_all)
    message(FATAL_ERROR "DXL_UI_GROUPS names a test twice")
endif()
list(LENGTH dxl_ui_all dxl_ui_count)
set_tests_properties(test_ui_scripts PROPERTIES DISABLED TRUE)
add_test(NAME test_ui_scripts_groups COMMAND test_ui_scripts --count ${dxl_ui_count})
