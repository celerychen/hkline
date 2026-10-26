
/* public: void __cdecl CChartCtrl::UndoPanZoom(void) __ptr64 */

void __thiscall CChartCtrl::UndoPanZoom(CChartCtrl *this)

{
                    /* 0x28170  4848  ?UndoPanZoom@CChartCtrl@@QEAAXXZ */
  *(int *)(this + 0x268) = *(int *)(this + 0x268) + -1;
  if ((0 < *(int *)(this + 0x268)) && (this[0x26c] != (CChartCtrl)0x0)) {
    this[0x26c] = (CChartCtrl)0x0;
    RefreshCtrl(this);
  }
  if (*(CChartAxis **)(this + 0x2e8) != (CChartAxis *)0x0) {
    CChartAxis::UndoZoom(*(CChartAxis **)(this + 0x2e8));
  }
  if (*(CChartAxis **)(this + 0x2e0) != (CChartAxis *)0x0) {
    CChartAxis::UndoZoom(*(CChartAxis **)(this + 0x2e0));
  }
  if (*(CChartAxis **)(this + 0x2f8) != (CChartAxis *)0x0) {
    CChartAxis::UndoZoom(*(CChartAxis **)(this + 0x2f8));
  }
  if (*(CChartAxis **)(this + 0x2f0) != (CChartAxis *)0x0) {
    CChartAxis::UndoZoom(*(CChartAxis **)(this + 0x2f0));
  }
  *(int *)(this + 0x268) = *(int *)(this + 0x268) + 1;
  if ((0 < *(int *)(this + 0x268)) && (this[0x26c] != (CChartCtrl)0x0)) {
    this[0x26c] = (CChartCtrl)0x0;
    RefreshCtrl(this);
  }
  return;
}

