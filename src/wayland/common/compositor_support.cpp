#include "compositor_support.h"

namespace ns::wayland {
CompositorData::CompositorData(CompositorSupport compositor)
    : m_activeCompositor(compositor) {
  using enum CompositorSupport;
  switch (compositor) {
  case Hyprland: m_specs = std::make_unique<HyprSpecs>(); break;
  default:       m_specs = std::make_unique<GenericWaylandSpecs>(); break;
  }
}

CompositorData::~CompositorData() = default;

CompositorSupport CompositorData::current() const { return m_activeCompositor; }

ICompositorSpecs *CompositorData::specs() const { return m_specs.get(); }

constexpr Compositor::Enum
CompositorData::supportFor(CompositorFeatureSupport feature) const {
  using enum CompositorFeatureSupport;
  switch (feature) {
  case ToplevelActivation: return Compositor::Hyprland;
  default:                 return Compositor::None;
  }
}

} // namespace ns::wayland
