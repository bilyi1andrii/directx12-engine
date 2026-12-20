#ifndef D3D12_ENGINE_LIGHTCONTROLS_H
#define D3D12_ENGINE_LIGHTCONTROLS_H

// Light widgets: they edit the ambient, specular and directional light, and the selected point or spot light.

#include "renderdata/Lights.h"

namespace ui {
    void EditEnvironment(render::LightEnvironment &environment);

    // returns true when colour edit ends, caller recolours marker once
    [[nodiscard]] bool EditLocalLight(render::LocalLight &light);
} // namespace ui

#endif // D3D12_ENGINE_LIGHTCONTROLS_H
