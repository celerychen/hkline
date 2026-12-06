#include "platform/IRenderBackend.h"

namespace plat {

std::unique_ptr<IRenderBackend> CreateRenderBackendMac();

std::unique_ptr<IRenderBackend> CreateRenderBackend() {
    return CreateRenderBackendMac();
}

} // namespace plat
