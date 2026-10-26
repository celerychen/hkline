
/* protected: void __cdecl CChartCtrl::OnVScroll(unsigned int,unsigned int,class CScrollBar *
   __ptr64) __ptr64 */

void __thiscall
CChartCtrl::OnVScroll(CChartCtrl *this,uint param_1,uint param_2,CScrollBar *param_3)

{
  CChartScrollBar *this_00;
  
                    /* 0x27890  3665  ?OnVScroll@CChartCtrl@@IEAAXIIPEAVCScrollBar@@@Z */
  this_00 = (CChartScrollBar *)
            __RTDynamicCast(param_3,0,&CScrollBar::RTTI_Type_Descriptor,
                            &CChartScrollBar::RTTI_Type_Descriptor,0);
  if (this_00 != (CChartScrollBar *)0x0) {
    CChartScrollBar::OnVScroll(this_00,param_1,param_2);
  }
  CWnd::OnVScroll((CWnd *)this,param_1,param_2,param_3);
  RefreshCtrl(this);
  return;
}

