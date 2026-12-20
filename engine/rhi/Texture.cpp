#include "rhi/Texture.h"

#include <array>
#include <exception>
#include <string>
#include <utility>

#include <directx/d3dx12.h>

#include "core/Assert.h"
#include "rhi/BindlessHeap.h"
#include "rhi/CommandContext.h"
#include "rhi/FrameContext.h"
#include "rhi/UploadContext.h"
#include "rhi/UploadRing.h"

namespace rhi {
    Texture::~Texture() {
        ENGINE_ASSERT_MSG(!IsValid() || std::uncaught_exceptions() > 0,
                          "Texture with bindless index {} destroyed without Destroy()", m_bindlessIndex);
    }

    Texture Texture::Create(NativeDevice *device, Allocator &allocator, UploadContext &upload, BindlessHeap &heap,
                            DXGI_FORMAT format, uint32_t faces, std::span<const TextureSubresourceData> subresources,
                            std::wstring_view name) {
        const auto subresourceCount = static_cast<uint32_t>(subresources.size());
        const uint32_t mipCount = subresourceCount / faces;
        const D3D12_RESOURCE_DESC desc =
            CD3DX12_RESOURCE_DESC::Tex2D(format, subresources[0].width, subresources[0].height,
                                         static_cast<UINT16>(faces), static_cast<UINT16>(mipCount));

        Texture texture;
        const std::wstring textureName(name);
        texture.m_allocation = allocator.CreateResource(D3D12_HEAP_TYPE_DEFAULT, desc, D3D12_RESOURCE_STATE_COPY_DEST,
                                                        nullptr, textureName);
        ID3D12Resource *resource = texture.Native();

        std::array<D3D12_PLACED_SUBRESOURCE_FOOTPRINT, kMaxTextureSubresources> footprints{};
        std::array<UINT, kMaxTextureSubresources> rowCounts{};
        std::array<UINT64, kMaxTextureSubresources> rowSizes{};
        UINT64 totalBytes = 0;

        // where each subresource and row go in staging, GPU wants rows 256-byte aligned
        device->GetCopyableFootprints(&desc, 0, subresourceCount, 0, footprints.data(), rowCounts.data(),
                                      rowSizes.data(), &totalBytes);

        const UploadAllocation staging = upload.AllocateStaging(totalBytes, textureName + L" upload");

        CommandContext &commands = upload.Commands();
        for (uint32_t subresource = 0; subresource < subresourceCount; ++subresource) {
            const TextureSubresourceData &source = subresources[subresource];
            D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = footprints[subresource];
            const uint64_t rowSize = rowSizes[subresource];
            const uint32_t rowCount = rowCounts[subresource];

            ENGINE_ASSERT_MSG((rowCount - 1) * source.rowPitch + rowSize <= source.pixels.size(),
                              "Subresource {}: {} rows of {} bytes do not fit in {} bytes of pixels", subresource,
                              rowCount, rowSize, source.pixels.size());

            // GPU rows are padded
            for (uint32_t row = 0; row < rowCount; ++row) {
                staging.WriteRange(footprint.Offset + uint64_t{row} * footprint.Footprint.RowPitch,
                                   source.pixels.subspan(row * source.rowPitch, rowSize));
            }

            texture.m_bytes += uint64_t{rowCount} * rowSize;
            footprint.Offset += staging.offset;
            commands.CopyTextureRegion(CD3DX12_TEXTURE_COPY_LOCATION(resource, subresource),
                                       CD3DX12_TEXTURE_COPY_LOCATION(staging.resource, footprint));
        }
        commands.Transition(resource, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

        texture.m_bindlessIndex = heap.Allocate();
        if (faces == 6) {
            heap.CreateTextureCubeSrv(texture.m_bindlessIndex, resource, format, mipCount);
        } else {
            heap.CreateTexture2DSrv(texture.m_bindlessIndex, resource, format, mipCount);
        }
        return texture;
    }

    void Texture::Destroy(FrameContext &frame, BindlessHeap &heap) {
        frame.DeferFree(heap, m_bindlessIndex);
        frame.DeferRelease(std::move(m_allocation));
        m_bindlessIndex = 0;
    }
} // namespace rhi
