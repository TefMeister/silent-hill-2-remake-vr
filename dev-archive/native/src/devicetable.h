// devicetable.h -- the places in the graphics device's function table hitchlog.cpp listens at; checked against the Windows SDK's own table
// by tests/hitchstat_test.cpp.
#pragma once

namespace sh2vr::devicetable {

constexpr int GRAPHICS_PROGRAM = 10;   // ID3D12Device::CreateGraphicsPipelineState
constexpr int COMPUTE_PROGRAM = 11;    // CreateComputePipelineState
constexpr int COMMITTED = 27;          // CreateCommittedResource
constexpr int HEAP = 28;               // CreateHeap
constexpr int PLACED = 29;             // CreatePlacedResource
constexpr int RESERVED = 30;           // CreateReservedResource
constexpr int STREAM_PROGRAM = 47;     // ID3D12Device2::CreatePipelineState

} // namespace sh2vr::devicetable
