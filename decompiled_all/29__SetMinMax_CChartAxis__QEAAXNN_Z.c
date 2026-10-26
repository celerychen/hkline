
/* public: void __cdecl CChartAxis::SetMinMax(double,double) __ptr64 */

void __thiscall CChartAxis::SetMinMax(CChartAxis *this,double param_1,double param_2)

{
                    /* 0x9ca0  4415  ?SetMinMax@CChartAxis@@QEAAXNN@Z */
  *(double *)(this + 0x30) = param_1;
  *(double *)(this + 0x28) = param_1;
  *(double *)(this + 0x38) = param_2;
  *(double *)(this + 0x20) = param_2;
  if ((param_1 == 0.0) && (param_2 == 0.0)) {
    FUN_180012c50(this + 0x160);
  }
  if (*(CChartScrollBar **)(this + 0x108) != (CChartScrollBar *)0x0) {
    CChartScrollBar::Refresh(*(CChartScrollBar **)(this + 0x108));
  }
  CChartCtrl::RefreshCtrl(*(CChartCtrl **)(this + 8));
  return;
}

