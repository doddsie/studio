cmake_minimum_required(VERSION 3.20)
project(ddistudio VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt6 Configuration
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Find Qt6 packages
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Widgets
    Gui
    Charts
    Xml
)

# SOEM library configuration
# Users should clone SOEM into external/SOEM or set SOEM_DIR
set(SOEM_DIR "${CMAKE_SOURCE_DIR}/external/SOEM" CACHE PATH "Path to SOEM library")
set(SOEM_AVAILABLE FALSE)

if(EXISTS "${SOEM_DIR}/CMakeLists.txt")
    message(STATUS "Found SOEM at: ${SOEM_DIR}")

    # Disable SOEM samples to speed up build
    set(SOEM_BUILD_SAMPLES OFF CACHE BOOL "Build SOEM samples" FORCE)

    # Add SOEM as subdirectory
    add_subdirectory(${SOEM_DIR} ${CMAKE_BINARY_DIR}/SOEM EXCLUDE_FROM_ALL)

    # Set include directories for SOEM 2.0.0
    # On macOS, SOEM uses Darwin-specific OSAL/OSHW with BSD compatibility
    if(APPLE)
        set(SOEM_PLATFORM_DIR "darwin")
    elseif(UNIX)
        set(SOEM_PLATFORM_DIR "linux")
    else()
        set(SOEM_PLATFORM_DIR "${CMAKE_SYSTEM_NAME}")
    endif()

    set(SOEM_INCLUDE_DIRS
        ${SOEM_DIR}/include
        ${SOEM_DIR}/osal
        ${SOEM_DIR}/osal/${SOEM_PLATFORM_DIR}
        ${SOEM_DIR}/oshw/${SOEM_PLATFORM_DIR}
        ${CMAKE_BINARY_DIR}/SOEM/include
    )
    set(SOEM_AVAILABLE TRUE)
    message(STATUS "SOEM 2.0.0 integrated successfully (Platform: ${SOEM_PLATFORM_DIR})")
else()
    message(WARNING "SOEM not found at ${SOEM_DIR}. Application will build but EtherCAT features will be disabled.")
    message(WARNING "Please clone SOEM: git clone --branch v2.0.0 https://github.com/OpenEtherCATsociety/SOEM.git external/SOEM")
endif()

# Source files
set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/ethercat/slaveinfo.cpp
    src/ethercat/ethercatmaster.cpp
    src/ethercat/networkscanner.cpp
    src/ethercat/pdoentry.cpp
    src/ethercat/sdoentry.cpp
    src/ui/adapterselectdialog.cpp
    src/ui/slavelistwidget.cpp
    src/ui/slavedetaildialog.cpp
    src/ui/pdomonitor.cpp
    src/ui/sdobrowser.cpp
    src/ui/configdialog.cpp
    src/ui/diagnosticwidget.cpp
    src/ui/pdomappingeditor.cpp
    src/ui/dcconfigdialog.cpp
    src/ui/topologyview.cpp
    src/ui/performanceprofiler.cpp
    src/models/slavelistmodel.cpp
    src/models/pdomodel.cpp
    src/models/sdobrowsermodel.cpp
    src/config/configmanager.cpp
    src/config/esiparser.cpp
)

set(HEADERS
    src/mainwindow.h
    src/ethercat/slaveinfo.h
    src/ethercat/ethercatmaster.h
    src/ethercat/networkscanner.h
    src/ethercat/pdoentry.h
    src/ethercat/sdoentry.h
    src/ui/adapterselectdialog.h
    src/ui/slavelistwidget.h
    src/ui/slavedetaildialog.h
    src/ui/pdomonitor.h
    src/ui/sdobrowser.h
    src/ui/configdialog.h
    src/ui/diagnosticwidget.h
    src/ui/pdomappingeditor.h
    src/ui/dcconfigdialog.h
    src/ui/topologyview.h
    src/ui/performanceprofiler.h
    src/models/slavelistmodel.h
    src/models/pdomodel.h
    src/models/sdobrowsermodel.h
    src/config/networkconfig.h
    src/config/configmanager.h
    src/config/esiparser.h
)

set(UI_FILES
    src/mainwindow.ui
)

set(RESOURCES
    resources/resources.qrc
)

# Create executable
add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
    ${UI_FILES}
    ${RESOURCES}
)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/ethercat
    ${CMAKE_SOURCE_DIR}/src/ui
    ${CMAKE_SOURCE_DIR}/src/config
    ${CMAKE_SOURCE_DIR}/src/models
)

if(SOEM_AVAILABLE)
    target_include_directories(${PROJECT_NAME} PRIVATE ${SOEM_INCLUDE_DIRS})
    target_compile_definitions(${PROJECT_NAME} PRIVATE SOEM_AVAILABLE)
endif()

# Link Qt6 libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Gui
    Qt6::Charts
    Qt6::Xml
)

# Link SOEM library if available
if(SOEM_AVAILABLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE soem)
endif()

# Platform-specific libraries
if(UNIX AND NOT APPLE)
    # Linux
    target_link_libraries(${PROJECT_NAME} PRIVATE pthread rt)
elseif(WIN32)
    # Windows
    target_link_libraries(${PROJECT_NAME} PRIVATE winmm ws2_32)
    # Note: WinPcap/Npcap linking is handled by SOEM
elseif(APPLE)
    # macOS
    # libpcap is built-in, no additional linking needed
endif()

# Installation
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

# Print configuration summary
message(STATUS "")
message(STATUS "=== ddistudio Configuration Summary ===")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ standard: C++${CMAKE_CXX_STANDARD}")
message(STATUS "Qt6 version: ${Qt6_VERSION}")
message(STATUS "SOEM directory: ${SOEM_DIR}")
if(SOEM_AVAILABLE)
    message(STATUS "SOEM available: YES")
else()
    message(STATUS "SOEM available: NO (UI testing mode)")
endif()
message(STATUS "=====================================")
message(STATUS "")
