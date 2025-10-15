add_library(BarrierUtils
    LLVMUtils.cpp
    ReportGenerator.cpp
)

target_include_directories(BarrierUtils PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

llvm_map_components_to_libnames(llvm_libs 
    Core
    Support
    TransformUtils
)

target_link_libraries(BarrierUtils PUBLIC 
    ${llvm_libs}
    BarrierAnalysis
)
