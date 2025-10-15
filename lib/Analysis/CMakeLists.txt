add_library(BarrierAnalysis
    HeuristicEngine.cpp
)

target_include_directories(BarrierAnalysis PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

llvm_map_components_to_libnames(llvm_libs 
    Core
    Support
    Analysis
)

target_link_libraries(BarrierAnalysis PUBLIC ${llvm_libs})
