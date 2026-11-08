#include "platform/IRenderBackend.h"
#include "platform/win/RendererD2D.h"

namespace plat {

// Windows：Direct2D 后端
std::unique_ptr<IRenderBackend> CreateRenderBackend() {
    return std::unique_ptr<IRenderBackend>(new D2DRenderBackend());
}

}  // namespace plat
