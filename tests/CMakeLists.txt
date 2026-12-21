include(FetchContent)

# Test-only dependency: fetched on demand, never installed alongside pke_ecs.
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.15.2
  GIT_SHALLOW TRUE
)

set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
if(MSVC)
  # Link the test binary against the same CRT as the library under test.
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
endif()

FetchContent_MakeAvailable(googletest)

# GoogleTest exposes its headers as SYSTEM includes (/external:I on MSVC). A
# machine-wide `vcpkg integrate install` can inject another gtest copy through a
# regular /I path, which MSVC searches first. Demote the fetched includes to
# regular ones so the version we pin is the one that gets compiled.
if(MSVC)
  foreach(gtest_target gtest gtest_main)
    if(TARGET ${gtest_target})
      set_target_properties(${gtest_target} PROPERTIES
        INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "")
    endif()
  endforeach()
endif()

add_executable(pke_ecs_tests
  EntityManagerTests.cpp
  EntitySetTests.cpp
  ComponentArrayTests.cpp
  EcsIntegrationTests.cpp
)

target_link_libraries(pke_ecs_tests
  PRIVATE
    pke::pke_ecs
    GTest::gtest_main
)

include(GoogleTest)
# Register every TEST() with CTest so failures are reported individually.
gtest_discover_tests(pke_ecs_tests)
