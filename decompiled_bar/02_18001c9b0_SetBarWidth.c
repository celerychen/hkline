
/* public: void __cdecl CChartBarSerie::SetBarWidth(int) __ptr64 */

void __thiscall CChartBarSerie::SetBarWidth(CChartBarSerie *this,int param_1)

{
                    /* 0x1c9b0  3998  ?SetBarWidth@CChartBarSerie@@QEAAXH@Z */
  *(int *)(this + 0x100) = param_1;
  CChartCtrl::RefreshCtrl(*(CChartCtrl **)(this + 8));
  return;
}

