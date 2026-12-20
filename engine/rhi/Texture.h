#ifndef D3D12_ENGINE_TEXTURE_H
#define D3D12_ENGINE_TEXTURE_H

// A 2D texture or a cubemap with all its mips in GPU memory, uploaded through a batch and read by shaders through its
// bindless slot. It is freed with a frame, after the GPU has finished with it.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "rhi/Allocator.h"
#include "rhi/RhiCommon.h"

namespace rhi {
    class BindlessHeap;
    class FrameContext;
    class UploadContext;

    inline constexpr uint32_t kMaxTextureSubresources = 6 * D3D12_REQ_MIP_LEVELS;

    struct TextureSubresourceData {
        uint32_t width = 0;
        uint32_t height = 0;
        uint64_t rowPitch = 0; // bytes
        std::span<const std::byte> pixels;
    };

    class Texture {
    public:
        Texture() = default;
        ~Texture();

        Texture(const Texture &) = delete;
        Texture &operator=(const Texture &) = delete;
        Texture(Texture &&) noexcept = default;
        Texture &operator=(Texture &&) = delete;

        [[nodiscard]] static Texture Create(NativeDevice *device, Allocator &allocator, UploadContext &upload,
                                            BindlessHeap &heap, DXGI_FORMAT format, uint32_t faces,
                                            std::span<const TextureSubresourceData> subresources,
                                            std::wstring_view name);

        void Destroy(FrameContext &frame, BindlessHeap &heap);

        [[nodiscard]] bool IsValid() const noexcept { return m_allocation != nullptr; }
        [[nodiscard]] uint32_t BindlessIndex() const noexcept { return m_bindlessIndex; }
        [[nodiscard]] uint64_t Bytes() const noexcept { return m_bytes; }
        [[nodiscard]] ID3D12Resource *Native() const noexcept { return m_allocation->GetResource(); }

    private:
        Allocation m_allocation;
        uint32_t m_bindlessIndex = 0;
        uint64_t m_bytes = 0; // pixels of every subresource, unpadded
    };
} // namespace rhi

#endif // D3D12_ENGINE_TEXTURE_H
