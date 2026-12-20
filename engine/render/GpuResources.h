#ifndef D3D12_ENGINE_GPURESOURCES_H
#define D3D12_ENGINE_GPURESOURCES_H

// Every mesh, texture, material and static list the renderer can draw. Assets create them, the passes look them up
// by handle, and new ones are uploaded before the frame that first draws them.

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <DirectXMath.h>

#include "rhi/Buffer.h"
#include "rhi/Texture.h"

#include "renderdata/GpuUploader.h"
#include "renderdata/Handles.h"
#include "renderdata/InstanceChunks.h"
#include "renderdata/Material.h"
#include "renderdata/MeshData.h"
#include "renderdata/RenderList.h"
#include "renderdata/TextureData.h"

namespace gpu {
    struct MaterialData;
}

namespace rhi {
    class Allocator;
    class BindlessHeap;
    class CommandQueue;
    class FrameContext;
    class UploadContext;
} // namespace rhi

namespace render {
    enum class VertexFormat : uint8_t {
        Mesh,
        Count,
    };

    struct GpuGeometry {
        rhi::Buffer vertices;
        rhi::Buffer indices;
        uint32_t vertexStride = 0;
        DXGI_FORMAT indexFormat = DXGI_FORMAT_UNKNOWN;
        VertexFormat vertexFormat = VertexFormat::Mesh;
    };

    // one submesh, index range into shared geometry
    struct GpuMesh {
        uint32_t geometry = 0;
        uint32_t firstIndex = 0;
        uint32_t indexCount = 0;
        int32_t baseVertex = 0;
        DirectX::XMFLOAT3 center{}; // for transparency sort
    };

    struct StaticTransparentObject {
        BatchKey key;
        uint32_t element = 0;
        DirectX::XMFLOAT3 position{}; // world sort point, computed once
    };

    // one instance buffer for whole list, one chunk
    struct GpuStaticList {
        rhi::Buffer instances;
        uint32_t instanceBufferIndex = 0; // bindless
        std::vector<InstanceDraw> draws;
        std::vector<StaticTransparentObject> transparent; // Blend objects, sorted each frame by view depth
    };

    struct TextureMemory {
        size_t count = 0;
        uint64_t bytes = 0;
    };

    class GpuResources final : public GpuUploader {
        // only Renderer creates defaults and destroys all
        friend class Renderer;

    public:
        GpuResources(rhi::NativeDevice *device, rhi::Allocator &allocator, rhi::UploadContext &upload,
                     rhi::CommandQueue &queue, rhi::BindlessHeap &bindlessHeap) noexcept;
        ~GpuResources() override;

        GpuResources(const GpuResources &) = delete;
        GpuResources &operator=(const GpuResources &) = delete;
        GpuResources(GpuResources &&) = delete;
        GpuResources &operator=(GpuResources &&) = delete;

        [[nodiscard]] std::vector<MeshHandle> CreateMesh(const MeshData &mesh, std::wstring_view name) override;

        [[nodiscard]] TextureHandle CreateTexture(const TextureData &data, std::wstring_view name) override;

        [[nodiscard]] TextureHandle UnloadedTexture() const noexcept override { return m_unloadedTexture; }

        [[nodiscard]] MaterialHandle CreateMaterial(const MaterialInfo &material) override;

        void ReleaseMesh(std::span<const MeshHandle> submeshes) override;

        void ReleaseTexture(TextureHandle texture) override;

        [[nodiscard]] StaticListHandle CreateStaticList(const RenderList &list, std::wstring_view name);

        [[nodiscard]] const GpuMesh &Mesh(MeshHandle handle) const { return m_meshes[handle.index]; }

        [[nodiscard]] const GpuGeometry &Geometry(uint32_t index) const { return m_geometries[index]; }

        [[nodiscard]] const MaterialInfo &Material(MaterialHandle handle) const { return m_materials[handle.index]; }

        [[nodiscard]] const GpuStaticList &StaticList(StaticListHandle handle) const {
            return m_staticLists[handle.index];
        }

        [[nodiscard]] TextureMemory LiveTextureMemory() const noexcept;

    private:
        void CreateDefaults();

        // only release, at shutdown after flush
        void DestroyAll(rhi::FrameContext &frame) noexcept;

        void DestroyReleased(rhi::FrameContext &frame) noexcept;

        void UploadPendingMaterials();

        [[nodiscard]] uint32_t MaterialTableIndex() const noexcept { return m_materialTableIndex; }

        [[nodiscard]] uint32_t AddGeometry(GpuGeometry geometry);
        [[nodiscard]] MeshHandle AddMesh(const GpuMesh &mesh);

        // opens upload batch
        void PrepareUpload(uint64_t bytes);

        [[nodiscard]] TextureHandle CreateSolidColorTexture(uint8_t red, uint8_t green, uint8_t blue, bool srgb,
                                                            std::wstring_view name);

        rhi::NativeDevice *m_device;
        rhi::Allocator &m_allocator;
        rhi::UploadContext &m_upload;
        rhi::CommandQueue &m_queue;
        rhi::BindlessHeap &m_bindlessHeap;

        // indices never reused, released ones keep their entry
        std::vector<GpuGeometry> m_geometries;
        std::vector<GpuMesh> m_meshes;
        std::unordered_map<uint32_t, rhi::Texture> m_textures;
        std::vector<rhi::Buffer> m_releasedBuffers;
        std::vector<rhi::Texture> m_releasedTextures;
        TextureHandle m_unloadedTexture;
        TextureHandle m_whiteTexture;
        TextureHandle m_flatNormalTexture;
        std::vector<MaterialInfo> m_materials;
        std::vector<gpu::MaterialData> m_pendingMaterialRows;
        std::optional<rhi::Buffer> m_materialTable;
        uint32_t m_materialTableIndex = 0; // bindless
        std::vector<GpuStaticList> m_staticLists;
    };
} // namespace render

#endif // D3D12_ENGINE_GPURESOURCES_H
