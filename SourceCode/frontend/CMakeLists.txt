cmake_minimum_required(VERSION 3.16)
project(CampusConnectQt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

add_executable(CampusConnect
    main.cpp
    src/ApiService.h
    src/ApiService.cpp
    src/Models.h
    src/MainWindow.h
    src/MainWindow.cpp
    src/Style.h
    src/pages/AuthPages.cpp
    src/pages/FeedPage.cpp
    src/pages/FriendsPage.cpp
    src/pages/StudyPage.cpp
    src/pages/ChatPage.cpp
    src/pages/NotificationsPage.cpp
    src/pages/ProfilePage.cpp
)

target_link_libraries(CampusConnect PRIVATE Qt6::Widgets Qt6::Network)


target_include_directories(CampusConnect PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
