cmake_minimum_required(VERSION 3.20)
set(PICO_BOARD pico2_w CACHE STRING "Server board")
if(NOT PICO_BOARD STREQUAL "pico2_w")
    message(FATAL_ERROR "This target uses the Pico 2 W pinout")
endif()
if(NOT PICO_SDK_PATH)
    set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
endif()
include("${PICO_SDK_PATH}/pico_sdk_init.cmake")
project(pico_doom_server C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

add_executable(doom_server main.c dashboard.c)

# Embed web/input-overlay.js, with its HTTP header, as a byte array served at
# /input-overlay.js. Editing the .js file triggers a reconfigure on next build.
set(INPUT_OVERLAY_JS "${CMAKE_CURRENT_SOURCE_DIR}/web/input-overlay.js")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${INPUT_OVERLAY_JS}")
file(READ "${INPUT_OVERLAY_JS}" input_overlay_hex HEX)
string(HEX "HTTP/1.0 200 OK\r\nContent-Type: text/javascript; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"
       input_overlay_header_hex)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," input_overlay_bytes
       "${input_overlay_header_hex}${input_overlay_hex}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/input_overlay_js.h.tmp"
     "/* Generated from web/input-overlay.js. Do not edit. */\n"
     "static const char input_overlay_js[] = {${input_overlay_bytes}};\n")
configure_file("${CMAKE_CURRENT_BINARY_DIR}/input_overlay_js.h.tmp"
               "${CMAKE_CURRENT_BINARY_DIR}/input_overlay_js.h" COPYONLY)
target_include_directories(doom_server PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
set(DOOM_WIFI_CONFIG "" CACHE FILEPATH "Local header with Wi-Fi settings")
option(DOOM_WIFI_AP "Serve the dashboard on a dedicated Wi-Fi network" OFF)
if(DOOM_WIFI_AP)
    if(NOT DOOM_WIFI_CONFIG)
        message(FATAL_ERROR "DOOM_WIFI_AP requires DOOM_WIFI_CONFIG with an SSID and WPA2 password")
    endif()
    target_sources(doom_server PRIVATE dhcp/dhcpserver.c)
    target_compile_definitions(doom_server PRIVATE DOOM_WIFI_AP=1)
endif()
if(DOOM_WIFI_CONFIG)
    configure_file("${DOOM_WIFI_CONFIG}" server_wifi_config.h COPYONLY)
    target_compile_definitions(doom_server PRIVATE DOOM_WIFI_CONFIG=1)
endif()
target_link_libraries(doom_server PRIVATE
    pico_stdlib hardware_uart pico_cyw43_arch_lwip_poll pico_lwip_http)
target_compile_definitions(doom_server PRIVATE PICO_STDIO_USB_STDOUT_TIMEOUT_US=1000)
pico_enable_stdio_usb(doom_server 1)
pico_enable_stdio_uart(doom_server 0)
pico_add_extra_outputs(doom_server)
