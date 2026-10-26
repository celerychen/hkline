
/* public: void __cdecl CChartGanttSerie::SetBarWidth(int) __ptr64 */

void __thiscall CChartGanttSerie::SetBarWidth(CChartGanttSerie *this,int param_1)

{
                    /* 0x4cd80  3999  ?SetBarWidth@CChartGanttSerie@@QEAAXH@Z */
  *(int *)(this + 0xf8) = param_1;
  CChartCtrl::RefreshCtrl(*(CChartCtrl **)(this + 8));
  return;
}

