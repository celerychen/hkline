
/* public: void __cdecl CChartCandlestickSerie::SetWidth(int) __ptr64 */

void __thiscall CChartCandlestickSerie::SetWidth(CChartCandlestickSerie *this,int param_1)

{
                    /* 0x1f970  4742  ?SetWidth@CChartCandlestickSerie@@QEAAXH@Z */
  *(int *)(this + 0xf8) = param_1;
  CChartCtrl::RefreshCtrl(*(CChartCtrl **)(this + 8));
  return;
}

