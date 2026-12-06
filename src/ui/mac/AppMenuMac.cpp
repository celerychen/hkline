#include "AppMenu.h"

namespace app_menu {

plat::MenuHandle Build(AppState&, plat::InstanceHandle, plat::WindowHandle) {
    return nullptr;
}

bool ShowIndicatorContextMenu(AppState&, plat::WindowHandle, int, int, int) {
    return false;
}

} // namespace app_menu
