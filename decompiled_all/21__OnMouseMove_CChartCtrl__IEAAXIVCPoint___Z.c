
/* protected: void __cdecl CChartCtrl::OnMouseMove(unsigned int,class CPoint) __ptr64 */

void __thiscall CChartCtrl::OnMouseMove(CChartCtrl *this,undefined8 param_2,POINT param_3)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  BOOL BVar4;
  HWND pHVar5;
  CWnd *pCVar6;
  CChartScrollBar *this_00;
  HCURSOR hCursor;
  CChartCtrl *pCVar7;
  longlong *plVar8;
  longlong lVar9;
  POINT local_res18 [2];
  
                    /* 0x29860  3457  ?OnMouseMove@CChartCtrl@@IEAAXIVCPoint@@@Z */
  local_res18[0] = param_3;
  if (((this[0x311] != (CChartCtrl)0x0) && (this[0x310] != (CChartCtrl)0x0)) &&
     ((param_3.x != (int)*(undefined8 *)(this + 0x314) ||
      (param_3.y != (int)((ulonglong)*(undefined8 *)(this + 0x314) >> 0x20))))) {
    *(int *)(this + 0x268) = *(int *)(this + 0x268) + -1;
    if ((0 < *(int *)(this + 0x268)) && (this[0x26c] != (CChartCtrl)0x0)) {
      this[0x26c] = (CChartCtrl)0x0;
      RefreshCtrl(this);
    }
    plVar8 = *(longlong **)(this + 0x2e0);
    if (plVar8 != (longlong *)0x0) {
      (**(code **)(*plVar8 + 0x78))(plVar8,*(undefined4 *)(this + 0x318),local_res18[0].y);
    }
    plVar8 = *(longlong **)(this + 0x2f0);
    if (plVar8 != (longlong *)0x0) {
      (**(code **)(*plVar8 + 0x78))(plVar8,*(undefined4 *)(this + 0x318),local_res18[0].y);
    }
    plVar8 = *(longlong **)(this + 0x2e8);
    if (plVar8 != (longlong *)0x0) {
      (**(code **)(*plVar8 + 0x78))(plVar8,*(undefined4 *)(this + 0x314),local_res18[0]);
    }
    plVar8 = *(longlong **)(this + 0x2f8);
    if (plVar8 != (longlong *)0x0) {
      (**(code **)(*plVar8 + 0x78))(plVar8,*(undefined4 *)(this + 0x314),local_res18[0]);
    }
    RefreshCtrl(this);
    *(int *)(this + 0x268) = *(int *)(this + 0x268) + 1;
    if ((0 < *(int *)(this + 0x268)) && (this[0x26c] != (CChartCtrl)0x0)) {
      this[0x26c] = (CChartCtrl)0x0;
      RefreshCtrl(this);
    }
    UpdateWindow(*(HWND *)(this + 0x40));
    *(POINT *)(this + 0x314) = local_res18[0];
  }
  if ((this[0x31d] != (CChartCtrl)0x0) && (this[0x31c] != (CChartCtrl)0x0)) {
    *(POINT *)(this + 0x328) = local_res18[0];
    InvalidateRect(*(HWND *)(this + 0x40),(RECT *)0x0,1);
  }
  pCVar7 = this + 0x2e0;
  lVar9 = 4;
  do {
    if (*(longlong *)pCVar7 != 0) {
      CChartScrollBar::OnMouseLeave(*(CChartScrollBar **)(*(longlong *)pCVar7 + 0x108));
    }
    pCVar7 = pCVar7 + 8;
    lVar9 = lVar9 + -1;
  } while (lVar9 != 0);
  pHVar5 = ChildWindowFromPoint(*(HWND *)(this + 0x40),local_res18[0]);
  pCVar6 = CWnd::FromHandle(pHVar5);
  if ((pCVar6 != (CWnd *)this) &&
     (this_00 = (CChartScrollBar *)
                __RTDynamicCast(pCVar6,0,&CWnd::RTTI_Type_Descriptor,
                                &CChartScrollBar::RTTI_Type_Descriptor,0),
     this_00 != (CChartScrollBar *)0x0)) {
    CChartScrollBar::OnMouseEnter(this_00);
  }
  BVar4 = PtInRect((RECT *)(this + 0x2ac),local_res18[0]);
  if (BVar4 != 0) {
    plVar8 = (longlong *)**(longlong **)(this + 0x360);
    if (plVar8 != *(longlong **)(this + 0x360)) {
      do {
        (**(code **)(*(longlong *)plVar8[4] + 8))((longlong *)plVar8[4],local_res18[0]);
        if (*(char *)((longlong)plVar8 + 0x29) == '\0') {
          plVar2 = (longlong *)plVar8[2];
          if (*(char *)((longlong)plVar2 + 0x29) == '\0') {
            cVar1 = *(char *)(*plVar2 + 0x29);
            plVar8 = plVar2;
            plVar2 = (longlong *)*plVar2;
            while (cVar1 == '\0') {
              cVar1 = *(char *)(*plVar2 + 0x29);
              plVar8 = plVar2;
              plVar2 = (longlong *)*plVar2;
            }
          }
          else {
            cVar1 = *(char *)(plVar8[1] + 0x29);
            plVar3 = (longlong *)plVar8[1];
            plVar2 = plVar8;
            while ((plVar8 = plVar3, cVar1 == '\0' && (plVar2 == (longlong *)plVar8[2]))) {
              cVar1 = *(char *)(plVar8[1] + 0x29);
              plVar3 = (longlong *)plVar8[1];
              plVar2 = plVar8;
            }
          }
        }
      } while (plVar8 != *(longlong **)(this + 0x360));
    }
    InvalidateRect(*(HWND *)(this + 0x40),(RECT *)0x0,1);
  }
  if ((this[0x388] == (CChartCtrl)0x0) &&
     (BVar4 = PtInRect((RECT *)(this + 0x2ac),local_res18[0]), BVar4 != 0)) {
    hCursor = (HCURSOR)0x0;
  }
  else {
    hCursor = LoadCursorA((HINSTANCE)0x0,(LPCSTR)0x7f00);
  }
  SetCursor(hCursor);
  SendMouseEvent(this,0,(CPoint *)local_res18);
  ChartDoPaintManage::MouseMoveDoPaint((ChartDoPaintManage *)(this + 0xd8),local_res18[0]);
  CWnd::Default((CWnd *)this);
  return;
}

