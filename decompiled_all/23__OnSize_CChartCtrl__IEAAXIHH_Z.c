
/* protected: void __cdecl CChartCtrl::OnSize(unsigned int,int,int) __ptr64 */

void __thiscall CChartCtrl::OnSize(CChartCtrl *this,uint param_1,int param_2,int param_3)

{
                    /* 0x27790  3593  ?OnSize@CChartCtrl@@IEAAXIHH@Z */
  CWnd::Default((CWnd *)this);
  if (((CDC *)(this + 0x270) != (CDC *)0x0) && (*(longlong *)(this + 0x278) != 0)) {
    CDC::DeleteDC((CDC *)(this + 0x270));
  }
  RefreshCtrl(this);
  return;
}

