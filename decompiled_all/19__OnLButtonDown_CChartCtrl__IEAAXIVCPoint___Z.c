
/* protected: void __cdecl CChartCtrl::OnLButtonDown(unsigned int,class CPoint) __ptr64 */

void __thiscall CChartCtrl::OnLButtonDown(CChartCtrl *this,undefined8 param_2,POINT param_3)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  BOOL BVar4;
  HWND pHVar5;
  longlong *plVar6;
  POINT local_res18 [2];
  
  local_res18[0] = param_3;
                    /* 0x29b50  3373  ?OnLButtonDown@CChartCtrl@@IEAAXIVCPoint@@@Z */
  CWnd::SetFocus((CWnd *)this);
  pHVar5 = SetCapture(*(HWND *)(this + 0x40));
  CWnd::FromHandle(pHVar5);
  if (this[0x31c] != (CChartCtrl)0x0) {
    this[0x31d] = (CChartCtrl)0x1;
    *(POINT *)(this + 800) = local_res18[0];
    *(POINT *)(this + 0x328) = local_res18[0];
  }
  BVar4 = PtInRect((RECT *)(this + 0x2ac),local_res18[0]);
  if (BVar4 != 0) {
    plVar6 = (longlong *)**(longlong **)(this + 0x360);
    if (plVar6 != *(longlong **)(this + 0x360)) {
      do {
        (**(code **)(*(longlong *)plVar6[4] + 0x10))((longlong *)plVar6[4],local_res18[0]);
        if (*(char *)((longlong)plVar6 + 0x29) == '\0') {
          plVar2 = (longlong *)plVar6[2];
          if (*(char *)((longlong)plVar2 + 0x29) == '\0') {
            cVar1 = *(char *)(*plVar2 + 0x29);
            plVar6 = plVar2;
            plVar2 = (longlong *)*plVar2;
            while (cVar1 == '\0') {
              cVar1 = *(char *)(*plVar2 + 0x29);
              plVar6 = plVar2;
              plVar2 = (longlong *)*plVar2;
            }
          }
          else {
            cVar1 = *(char *)(plVar6[1] + 0x29);
            plVar3 = (longlong *)plVar6[1];
            plVar2 = plVar6;
            while ((plVar6 = plVar3, cVar1 == '\0' && (plVar2 == (longlong *)plVar6[2]))) {
              cVar1 = *(char *)(plVar6[1] + 0x29);
              plVar3 = (longlong *)plVar6[1];
              plVar2 = plVar6;
            }
          }
        }
      } while (plVar6 != *(longlong **)(this + 0x360));
    }
    InvalidateRect(*(HWND *)(this + 0x40),(RECT *)0x0,1);
  }
  SendMouseEvent(this,2,(CPoint *)local_res18);
  ChartDoPaintManage::LBottomDownDoPaint((ChartDoPaintManage *)(this + 0xd8),local_res18[0]);
  CWnd::Default((CWnd *)this);
  return;
}

