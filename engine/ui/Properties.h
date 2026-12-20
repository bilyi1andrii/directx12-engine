#ifndef D3D12_ENGINE_PROPERTIES_H
#define D3D12_ENGINE_PROPERTIES_H

// A property table: a label on the left, a full-width widget on the right.

#include <string_view>

namespace ui {
    [[nodiscard]] bool BeginProperties(const char *id);
    void EndProperties();

    void Property(std::string_view label);

    void Hint(const char *text);
} // namespace ui

#endif // D3D12_ENGINE_PROPERTIES_H
