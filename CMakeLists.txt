cmake_minimum_required(VERSION 3.28)

set (CMAKE_CONFIGURATION_TYPES Debug Release)

project(EDRobot LANGUAGES CXX VERSION 0.9.4.1)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(BUILD_SHARED_LIBS TRUE)

set(OpenCV_ROOT "${VCPKG_INSTALLED_DIR}/x64-windows/share/opencv4")
find_package(OpenCV REQUIRED)

#find_package(Gettext REQUIRED)
find_library(GETTEXT_LIBRARIES intl iconv)
find_package(OpenSSL REQUIRED)
find_package(CURL REQUIRED)
find_package(cpr CONFIG REQUIRED)
find_package(cpptrace CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
add_library(vJoyInterface SHARED IMPORTED)
set_property(TARGET vJoyInterface PROPERTY IMPORTED_LOCATION_RELEASE "${CMAKE_SOURCE_DIR}/thirdparty/vjoy/lib/x64/vJoyInterface.dll")
set_property(TARGET vJoyInterface PROPERTY IMPORTED_LOCATION "${CMAKE_SOURCE_DIR}/thirdparty/vjoy/lib/x64/vJoyInterface.dll")
set_property(TARGET vJoyInterface PROPERTY IMPORTED_IMPLIB "${CMAKE_SOURCE_DIR}/thirdparty/vjoy/lib/x64/vJoyInterface.lib")

find_package(Tesseract CONFIG REQUIRED)
find_package(ZLIB REQUIRED)

add_compile_definitions(UNICODE)
add_compile_definitions(NOMINMAX)
add_compile_definitions(ELPP_NO_DEFAULT_LOG_FILE ELPP_THREAD_SAFE)
add_compile_definitions(SQLITE_ENABLE_COLUMN_METADATA)
string(REPLACE "/EHsc" "/EHa" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
string(REPLACE "/EHs" "/EHa" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
add_compile_options(/Zc:__cplusplus /await:strict /utf-8 /Zi /EHa)
add_link_options(/DEBUG /PDBCOMPRESS)

add_executable(EDRobot WIN32
        EDRobot.manifest
        ed.natvis
        src/pch.cpp
        src/pch.h
        src/ed_opencv.h
        src/ed_spdlog.h
        src/Types.h
        src/main.cpp
        src/CargoManager.cpp
        src/CargoManager.h
        src/ClassifyEnv.cpp
        src/ClassifyEnv.h
        src/Configuration.cpp
        src/EventParser.cpp
        src/Configuration.h
        src/FuzzyMatch.cpp
        src/FuzzyMatch.h
        src/Keyboard.cpp
        src/Keyboard.h
        src/Master.cpp
        src/Master.h
        src/OCR.cpp
        src/OCR.h
        src/ShipStats.cpp
        src/ShipStats.h
        src/State.h
        src/Utils.cpp
        src/Utils.h

        src/ai/AIManager.cpp
        src/ai/AIManager.h
        src/ai/AIUtils.cpp
        src/ai/AIUtils.h
        src/ai/AutopilotTasks.cpp
        src/ai/AutopilotTasks.h
        src/ai/CarrierTasks.h
        src/ai/CarrierTasks.cpp
        src/ai/ColonizationTasks.cpp
        src/ai/ColonizationTasks.h
        src/ai/ContactsTasks.cpp
        src/ai/ContactsTasks.h
        src/ai/EmergencyTasks.h
        src/ai/EmergencyTasks.cpp
        src/ai/ExplorationTasks.h
        src/ai/ExplorationTasks.cpp
        src/ai/NavList.cpp
        src/ai/NavList.h
        src/ai/ShipTracker.cpp
        src/ai/Task.cpp
        src/ai/Task.h
        src/ai/TaskTemplate.cpp
        src/ai/TaskTemplate.h
        src/ai/TaskDebug.cpp
        src/ai/TaskDebug.h
        src/ai/TradeTasks.cpp
        src/ai/TradeTasks.h
        src/ai/Types.h

        src/db/DB.h
        src/db/DB.cpp
        src/db/JsonCode.cpp
        src/db/CborCode.cpp

        src/detect/Detector.h
        src/detect/Detector.cpp
        src/detect/Compass.cpp
        src/detect/Compass.h
        src/detect/ImageTemplate.cpp
        src/detect/Filters.h
        src/detect/Filters.cpp
        src/detect/Lines.cpp
        src/detect/Lines.h
        src/detect/NavPanel.cpp
        src/detect/NavPanel.h
        src/detect/TextDetector.h
        src/detect/TextDetector.cpp
        src/detect/Tiles.cpp
        src/detect/Tiles.h

        src/gal/Galaxy.h
        src/gal/Galaxy.cpp
        src/gal/GalaxyNav.cpp
        src/gal/StarSystem.cpp
        src/gal/StarSystem.h
        src/gal/Symbols.cpp
        src/gal/Convert.cpp
        src/gal/GalaxyTest.cpp

        src/js/internal/impl.h
        src/js/internal/key.h
        src/js/internal/str.h
        src/js/internal/arr.h
        src/js/value.h
        src/js/parser.h
        src/js/small_map.h
        src/js/symbol.h
        src/js/vector.h
        src/js/Enum.h
        src/js/Enum.cpp

        src/net/NetUtils.cpp
        src/net/NetUtils.h
        src/net/RavenColonial.cpp
        src/net/RavenColonial.h
        src/net/EDDN.cpp
        src/net/EDDN.h
        src/net/HttpInterceptor.cpp
        src/net/HttpInterceptor.h
        src/net/EDSM.cpp
        src/net/EDSM.h
        src/net/Spansh.h
        src/net/Spansh.cpp

        src/ui/UIMainDialog.cpp
        src/ui/UIMainDialog.h
        src/ui/UIControl.cpp
        src/ui/UIControl.h
        src/ui/UIControlDialog.cpp
        src/ui/UIControlDialog.h
        src/ui/UIDebug.cpp
        src/ui/UIDebug.h
        src/ui/UIDialog.cpp
        src/ui/UIDialog.h
        src/ui/UIEditBookmarks.cpp
        src/ui/UIEditBookmarks.h
        src/ui/UIEditSystem.cpp
        src/ui/UIEditSystem.h
        src/ui/UIEditTask.cpp
        src/ui/UIEditTask.h
        src/ui/UILayout.h
        src/ui/UIManager.cpp
        src/ui/UIManager.h
        src/ui/UISelectRect.cpp
        src/ui/UISelectRect.h
        src/ui/UIShowCargo.cpp
        src/ui/UIShowCargo.h
        src/ui/UIShowTask.cpp
        src/ui/UIShowTask.h
        src/ui/UIShowStartup.cpp
        src/ui/UIShowStartup.h
        src/ui/UIToast.cpp
        src/ui/UIToast.h
        src/ui/UIWindow.cpp
        src/ui/UIWindow.h
        src/ui/wl_cargobox.h
        src/ui/wl_popup_menu.h
        src/ui/wl_svg_button.h
        src/ui/wl_tooltip.h

        src/widget/EDWidget.cpp
        src/widget/EDWidget.h
        src/widget/Button.h
        src/widget/Button.cpp
        src/widget/List.h
        src/widget/List.cpp
        src/widget/LoadScreens.cpp

        src/Capturer.h
        src/capture/Capturer.cpp
        src/capture/CapturerWin32.cpp
        src/capture/CapturerWin32.h
        src/capture/CapturerDXGI.cpp
        src/capture/CapturerDXGI.h
        src/capture/CaptureWinRT.cpp
        src/capture/CapturerWinRT.h

        ui/Dialogs.rc

        thirdparty/dirlistener/ReadDirectoryChanges.cpp
        thirdparty/dirlistener/ReadDirectoryChanges.h
        thirdparty/dirlistener/ReadDirectoryChangesPrivate.cpp
        thirdparty/dirlistener/ReadDirectoryChangesPrivate.h
        thirdparty/dirlistener/ThreadSafeQueue.h
        thirdparty/CLI11/CLI11.hpp
        thirdparty/glob/glob.cpp
        thirdparty/glob/glob.h
        thirdparty/vjoy/vjoyinterface.h
        thirdparty/xml/xml.h
        thirdparty/SQLiteCpp/Backup.cpp
        thirdparty/SQLiteCpp/Column.cpp
        thirdparty/SQLiteCpp/Database.cpp
        thirdparty/SQLiteCpp/Exception.cpp
        thirdparty/SQLiteCpp/Savepoint.cpp
        thirdparty/SQLiteCpp/Statement.cpp
        thirdparty/SQLiteCpp/Transaction.cpp
)


set_target_properties(EDRobot PROPERTIES WIN32_EXECUTABLE TRUE)

target_precompile_headers(EDRobot PUBLIC src/pch.h)
target_compile_definitions(EDRobot PUBLIC "EDROBOT_VERSION=\"${PROJECT_VERSION}\"" )
target_include_directories(EDRobot PRIVATE ${OpenCV_INCLUDE_DIRS})
target_include_directories(EDRobot PRIVATE "${VCPKG_INSTALLED_DIR}/x64-windows/include")
target_include_directories(EDRobot PRIVATE thirdparty)

target_link_libraries(EDRobot PRIVATE ${GETTEXT_LIBRARIES})
target_link_libraries(EDRobot PRIVATE ${OpenCV_LIBS})
target_link_libraries(EDRobot PRIVATE Tesseract::libtesseract)
target_link_libraries(EDRobot PRIVATE ZLIB::ZLIB)
target_link_libraries(EDRobot PRIVATE OpenSSL::SSL CURL::libcurl cpr::cpr)
target_link_libraries(EDRobot PRIVATE unofficial::sqlite3::sqlite3)
target_link_libraries(EDRobot PRIVATE spdlog::spdlog)
target_link_libraries(EDRobot PRIVATE dxgi d3d11 winmm shcore dwmapi d2d1 windowsapp)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_link_libraries(EDRobot PRIVATE cpptrace::cpptrace)
endif()

function(copy_target_dll target)
  get_target_property(LocationOfDLL ${target} IMPORTED_LOCATION_RELEASE)
  add_custom_command(TARGET EDRobot POST_BUILD
          COMMAND ${CMAKE_COMMAND} -E copy_if_different
          "${LocationOfDLL}"
          "$<TARGET_FILE_DIR:EDRobot>"
  )
endfunction()
function(copy_release_dll dll)
  add_custom_command(TARGET EDRobot POST_BUILD
          COMMAND ${CMAKE_COMMAND} -E copy_if_different
          "${VCPKG_INSTALLED_DIR}/x64-windows/bin/${dll}.dll"
          "$<TARGET_FILE_DIR:EDRobot>"
  )
endfunction()

target_link_libraries(EDRobot PRIVATE vJoyInterface)
copy_target_dll(vJoyInterface)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  copy_target_dll(leptonica)
  copy_target_dll(Tesseract::libtesseract)
  copy_release_dll(libcurl)
  copy_release_dll(tiff)
  copy_release_dll(libpng16)
  copy_release_dll(zlib1)
endif()

install(TARGETS EDRobot RUNTIME_DEPENDENCIES
        PRE_EXCLUDE_REGEXES "api-ms-win-.*\.dll" "ext-ms-.*\.dll"
        POST_INCLUDE_REGEXES [[.*msvcp140.*\.dll]]
        POST_INCLUDE_REGEXES [[.*vcruntime140.*\.dll]]
        POST_EXCLUDE_REGEXES [[.*system32.*\.dll]]
)
install(DIRECTORY config/templates DESTINATION "." FILES_MATCHING PATTERN "*.png")
install(DIRECTORY config/locales DESTINATION ".")
install(DIRECTORY config/tessdata DESTINATION ".")
install(DIRECTORY config/ControlSchemes DESTINATION ".")
install(FILES
        config/eddb.json5
        config/commodity-database.json5
        config/default-configuration.json5
        config/screens.json5
        config/game-var.json5
        config/unique-bodies.json5
        DESTINATION ".")
install(FILES EDRobot.cmd.in DESTINATION "." RENAME EDRobot.cmd)
install(FILES README.md DESTINATION ".")

set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_FILE_NAME "EDRobot-${PROJECT_VERSION}")
include(CPack)
