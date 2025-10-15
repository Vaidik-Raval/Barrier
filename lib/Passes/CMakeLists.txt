add_library(BarrierPasses
    ControlFlowFlattening.cpp
    BogusCodeInsertion.cpp
    StringEncryption.cpp
)

target_include_directories(BarrierPasses PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

llvm_map_components_to_libnames(llvm_libs 
    Core
    Support
    TransformUtils
    Analysis
)

target_link_libraries(BarrierPasses PUBLIC 
    ${llvm_libs}
    BarrierUtils
)
