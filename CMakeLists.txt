cmake_minimum_required( VERSION 3.14)
project(distributed_system LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(nlohmann_json)


add_library(raft_core
src/Node/Node.cpp
src/Node/VirtualClock.cpp
src/Protocol/MessageQueue.cpp
src/Protocol/MessageSerializer.cpp
src/Raft/RaftNode.cpp)

target_include_directories(raft_core PUBLIC include)
target_link_libraries(raft_core PUBLIC nlohmann_json::nlohmann_json)

add_executable(raft_sim src/main.cpp)
target_link_libraries(raft_sim PRIVATE raft_core)

add_executable(split_vote_demo Tests/Test_split_vote.cpp)
target_link_libraries(split_vote_demo PRIVATE raft_core)

enable_testing()
find_package(GTest REQUIRED)
add_executable(raft_test
Tests/Test_virtual_clock_and_message_queue.cpp
Tests/Test_Machine_node_state.cpp)

target_link_libraries(raft_test PRIVATE raft_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(raft_test)
