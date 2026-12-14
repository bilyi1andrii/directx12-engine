#include "rhi/BindlessHeap.h"

#include <format>
#include <stdexcept>
#include <string>

#include "core/Assert.h"
#include "core/ThrowIfFailed.h"

namespace rhi {
    using core::ThrowIfFailed;

    BindlessHeap::BindlessHeap(NativeDevice *device, uint32_t capacity, std::wstring_view name)
        : m_device(device), m_capacity(capacity) {
        const D3D12_DESCRIPTOR_HEAP_DESC desc{
            .Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
            .NumDescriptors = capacity,
            .Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE,
            .NodeMask = 0,
        };
        ThrowIfFailed(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&m_heap)));
        ThrowIfFailed(m_heap->SetName(std::wstring(name).c_str()));

        m_cpuStart = m_heap->GetCPUDescriptorHandleForHeapStart();
        m_gpuStart = m_heap->GetGPUDescriptorHandleForHeapStart();
        m_descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        m_freeIndices.reserve(capacity);
        for (uint32_t i = capacity; i > 0; --i) {
            m_freeIndices.push_back(i - 1);
        }
        m_allocated.assign(capacity, false);
    }

    BindlessHeap::~BindlessHeap() {
        ENGINE_ASSERT_MSG(m_freeIndices.size() == m_capacity, "{} bindless index(es) still allocated",
                          m_capacity - m_freeIndices.size());
    }

    uint32_t BindlessHeap::Allocate() {
        if (m_freeIndices.empty()) {
            throw std::runtime_error(std::format("Bindless descriptor heap is full ({} descriptors)", m_capacity));
        }
        const uint32_t index = m_freeIndices.back();
        m_freeIndices.pop_back();
        m_allocated[index] = true;
        return index;
    }

    void BindlessHeap::Free(uint32_t index) noexcept {
        ENGINE_ASSERT_MSG(index < m_capacity && m_allocated[index], "Bindless index {} freed twice or not allocated",
                          index);
        m_allocated[index] = false;
        m_freeIndices.push_back(index);
    }

    void BindlessHeap::CreateStructuredBufferSrv(uint32_t index, ID3D12Resource *buffer, uint64_t firstElement,
                                                 uint32_t numElements, uint32_t strideBytes) {
        ENGINE_ASSERT_MSG(index < m_capacity && m_allocated[index], "Bindless index {} is not allocated", index);

        const D3D12_SHADER_RESOURCE_VIEW_DESC desc{
            .Format = DXGI_FORMAT_UNKNOWN,
            .ViewDimension = D3D12_SRV_DIMENSION_BUFFER,
            .Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING,
            .Buffer = {.FirstElement = firstElement,
                       .NumElements = numElements,
                       .StructureByteStride = strideBytes,
                       .Flags = D3D12_BUFFER_SRV_FLAG_NONE},
        };
        m_device->CreateShaderResourceView(buffer, &desc, CpuHandle(index));
    }

    void BindlessHeap::CreateTexture2DSrv(uint32_t index, ID3D12Resource *texture, DXGI_FORMAT format,
                                          uint32_t mipLevels) {
        ENGINE_ASSERT_MSG(index < m_capacity && m_allocated[index], "Bindless index {} is not allocated", index);

        const D3D12_SHADER_RESOURCE_VIEW_DESC desc{
            .Format = format,
            .ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D,
            .Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING,
            .Texture2D = {.MostDetailedMip = 0, .MipLevels = mipLevels, .PlaneSlice = 0, .ResourceMinLODClamp = 0.0f},
        };
        m_device->CreateShaderResourceView(texture, &desc, CpuHandle(index));
    }

    void BindlessHeap::CreateTextureCubeSrv(uint32_t index, ID3D12Resource *texture, DXGI_FORMAT format,
                                            uint32_t mipLevels) {
        ENGINE_ASSERT_MSG(index < m_capacity && m_allocated[index], "Bindless index {} is not allocated", index);

        const D3D12_SHADER_RESOURCE_VIEW_DESC desc{
            .Format = format,
            .ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE,
            .Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING,
            .TextureCube = {.MostDetailedMip = 0, .MipLevels = mipLevels, .ResourceMinLODClamp = 0.0f},
        };
        m_device->CreateShaderResourceView(texture, &desc, CpuHandle(index));
    }

    D3D12_CPU_DESCRIPTOR_HANDLE BindlessHeap::CpuHandle(uint32_t index) const noexcept {
        return {m_cpuStart.ptr + static_cast<SIZE_T>(index) * m_descriptorSize};
    }

    D3D12_GPU_DESCRIPTOR_HANDLE BindlessHeap::GpuHandle(uint32_t index) const noexcept {
        return {m_gpuStart.ptr + static_cast<UINT64>(index) * m_descriptorSize};
    }

    uint32_t BindlessHeap::IndexOf(D3D12_CPU_DESCRIPTOR_HANDLE handle) const noexcept {
        return static_cast<uint32_t>((handle.ptr - m_cpuStart.ptr) / m_descriptorSize);
    }
} // namespace rhi
