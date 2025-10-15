add_executable(barrier
    barrier.cpp
)

target_include_directories(barrier PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

llvm_map_components_to_libnames(llvm_libs
    Core
    IRReader
    BitcodeWriter
    Support
    Passes
)

target_link_libraries(barrier PRIVATE
    ${llvm_libs}
    BarrierAnalysis
    BarrierPasses
    BarrierUtils
)

# Install target
install(TARGETS barrier DESTINATION bin)
