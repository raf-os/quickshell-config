#pragma once

#include <cstdint>
#include <memory>

#include <QByteArrayView>
#include <QList>
#include <QObject>

namespace ns::wayland {
namespace Compositor {
Q_NAMESPACE

enum class Enum : uint32_t { // NOLINT
  None     = 0,
  Hyprland = 1 << 0
};

Q_ENUM_NS(Enum)
} // namespace Compositor

using CompositorSupport = Compositor::Enum;

struct CompositorFeatures {
  bool workspaceIntrospection = false;
};

class ICompositorSpecs {
public:
  virtual ~ICompositorSpecs() = default;

  [[nodiscard]] virtual constexpr QList<QByteArrayView>
                                                     workspaceProps() const = 0;
  [[nodiscard]] virtual constexpr QByteArrayView     name() const           = 0;
  [[nodiscard]] virtual constexpr CompositorFeatures features() const       = 0;
};

class GenericWaylandSpecs : public ICompositorSpecs {
public:
  ~GenericWaylandSpecs() override = default;

  [[nodiscard]] constexpr QList<QByteArrayView>
  workspaceProps() const override {
    return {};
  }

  [[nodiscard]] constexpr QByteArrayView name() const override {
    return "Generic Wayland Compositor";
  }

  [[nodiscard]] constexpr CompositorFeatures features() const override {
    return {};
  }
};

class HyprSpecs : public ICompositorSpecs {
public:
  ~HyprSpecs() override = default;

  [[nodiscard]] constexpr QList<QByteArrayView>
  workspaceProps() const override {
    return {"hypr_id", "monitorId", "address", "lastWindowAddress"};
  }

  [[nodiscard]] constexpr QByteArrayView name() const override {
    return "Hyprland";
  }

  [[nodiscard]] constexpr CompositorFeatures features() const override {
    return {.workspaceIntrospection = true};
  }
};

class CompositorData {
public:
  explicit CompositorData(CompositorSupport compositor);
  ~CompositorData();

  [[nodiscard]] CompositorSupport  current() const;
  [[nodiscard]] ICompositorSpecs  *specs() const;
  [[nodiscard]] CompositorFeatures features() const;

private:
  CompositorSupport                 m_activeCompositor;
  std::unique_ptr<ICompositorSpecs> m_specs = nullptr;
};
} // namespace ns::wayland
