
/* public: void __cdecl CChartLineSerie::SetWidth(int) __ptr64 */

void __thiscall CChartLineSerie::SetWidth(CChartLineSerie *this,int param_1)

{
                    /* 0x4ee60  4743  ?SetWidth@CChartLineSerie@@QEAAXH@Z */
  *(int *)(this + 0xf8) = param_1;
  CChartCtrl::RefreshCtrl(*(CChartCtrl **)(this + 8));
  return;
}

