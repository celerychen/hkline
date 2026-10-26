
/* protected: void __cdecl CChartCtrl::OnHScroll(unsigned int,unsigned int,class CScrollBar *
   __ptr64) __ptr64 */

void __thiscall
CChartCtrl::OnHScroll(CChartCtrl *this,uint param_1,uint param_2,CScrollBar *param_3)

{
  CChartScrollBar *this_00;
  
                    /* 0x27800  3323  ?OnHScroll@CChartCtrl@@IEAAXIIPEAVCScrollBar@@@Z */
  this_00 = (CChartScrollBar *)
            __RTDynamicCast(param_3,0,&CScrollBar::RTTI_Type_Descriptor,
                            &CChartScrollBar::RTTI_Type_Descriptor,0);
  if (this_00 != (CChartScrollBar *)0x0) {
    CChartScrollBar::OnHScroll(this_00,param_1,param_2);
  }
  CWnd::OnHScroll((CWnd *)this,param_1,param_2,param_3);
  RefreshCtrl(this);
  return;
}

