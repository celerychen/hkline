#include "FormulaManager.h"

#include <filesystem>

namespace formula_manager {
namespace {
void (*g_changed_cb)() = nullptr;
}

std::string FormulasDir() {
    std::string dir = "./formulas";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return dir;
}

bool SaveFormula(const FormulaDef&) { return false; }
bool LoadFormula(const std::string&, FormulaDef&) { return false; }
bool DeleteFormula(FormulaType, const std::string&) { return false; }
std::vector<FormulaDef> ListFormulas(FormulaType) { return {}; }

bool RunFormulaEditor(plat::WindowHandle, AppState*, FormulaDef&, bool) { return false; }
void RunFormulaManager(plat::WindowHandle, AppState*) {}

bool FindFormulaDef(const std::string&, FormulaDef&) { return false; }
void ApplyFormula(AppState*, const FormulaDef&) {}
void EditCurrentFormula(plat::WindowHandle, AppState*) {}
void RemoveCurrentFormula(AppState*) {}

void RegisterFormulaChangedCallback(void (*cb)()) { g_changed_cb = cb; }
void NotifyFormulaChanged() { if (g_changed_cb) g_changed_cb(); }

void RefreshUserFormulas() {}
int FormulaCount() { return 0; }
std::wstring FormulaDisplayName(int) { return {}; }
bool FormulaIsMain(int) { return false; }
std::vector<int> SearchFormulas(const std::wstring&) { return {}; }
int FindFormulaByName(const std::wstring&) { return -1; }
void ApplyUserFormulaByIndex(AppState*, int) {}

} // namespace formula_manager
