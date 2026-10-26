
/* protected: void __cdecl CChartCtrl::OnLButtonUp(unsigned int,class CPoint) __ptr64 */

void __thiscall CChartCtrl::OnLButtonUp(CChartCtrl *this,undefined8 param_2,POINT param_3)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  BOOL BVar4;
  longlong *plVar5;
  undefined8 uVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  undefined4 uVar10;
  POINT local_res18 [2];
  
  local_res18[0] = param_3;
                    /* 0x29c80  3398  ?OnLButtonUp@CChartCtrl@@IEAAXIVCPoint@@@Z */
  ReleaseCapture();
  this[0x31d] = (CChartCtrl)0x0;
  if (this[0x31c] != (CChartCtrl)0x0) {
    if (*(int *)(this + 800) <= *(int *)(this + 0x328)) {
      if (*(int *)(this + 0x324) <= *(int *)(this + 0x32c)) {
        if ((*(int *)(this + 800) != *(int *)(this + 0x328)) &&
           (*(int *)(this + 0x324) != *(int *)(this + 0x32c))) {
          plVar5 = *(longlong **)(this + 0x2e8);
          if (plVar5 != (longlong *)0x0) {
            if (*(char *)((longlong)plVar5 + 0x11) == '\0') {
              uVar6 = (**(code **)(*plVar5 + 0x20))();
              uVar9 = (undefined4)uVar6;
              uVar10 = (undefined4)((ulonglong)uVar6 >> 0x20);
              uVar6 = (**(code **)(**(longlong **)(this + 0x2e8) + 0x20))
                                (*(longlong **)(this + 0x2e8),*(undefined4 *)(this + 0x328));
              uVar7 = (undefined4)uVar6;
              uVar8 = (undefined4)((ulonglong)uVar6 >> 0x20);
            }
            else {
              uVar6 = (**(code **)(*plVar5 + 0x20))();
              uVar7 = (undefined4)uVar6;
              uVar8 = (undefined4)((ulonglong)uVar6 >> 0x20);
              uVar6 = (**(code **)(**(longlong **)(this + 0x2e8) + 0x20))
                                (*(longlong **)(this + 0x2e8),*(undefined4 *)(this + 0x328));
              uVar9 = (undefined4)uVar6;
              uVar10 = (undefined4)((ulonglong)uVar6 >> 0x20);
            }
            (**(code **)(**(longlong **)(this + 0x2e8) + 0x80))
                      (*(longlong **)(this + 0x2e8),CONCAT44(uVar10,uVar9),CONCAT44(uVar8,uVar7));
          }
          plVar5 = *(longlong **)(this + 0x2e0);
          if (plVar5 != (longlong *)0x0) {
            if (*(char *)((longlong)plVar5 + 0x11) == '\0') {
              uVar6 = (**(code **)(*plVar5 + 0x20))(plVar5,*(undefined4 *)(this + 0x32c));
              uVar9 = (undefined4)uVar6;
              uVar10 = (undefined4)((ulonglong)uVar6 >> 0x20);
              uVar6 = (**(code **)(**(longlong **)(this + 0x2e0) + 0x20))
                                (*(longlong **)(this + 0x2e0),*(undefined4 *)(this + 0x324));
              uVar7 = (undefined4)uVar6;
              uVar8 = (undefined4)((ulonglong)uVar6 >> 0x20);
            }
            else {
              uVar6 = (**(code **)(*plVar5 + 0x20))();
              uVar7 = (undefined4)uVar6;
              uVar8 = (undefined4)((ulonglong)uVar6 >> 0x20);
              uVar6 = (**(code **)(**(longlong **)(this + 0x2e0) + 0x20))
                                (*(longlong **)(this + 0x2e0),*(undefined4 *)(this + 0x324));
              uVar9 = (undefined4)uVar6;
              uVar10 = (undefined4)((ulonglong)uVar6 >> 0x20);
            }
            (**(code **)(**(longlong **)(this + 0x2e0) + 0x80))
                      (*(longlong **)(this + 0x2e0),CONCAT44(uVar10,uVar9),CONCAT44(uVar8,uVar7));
          }
          plVar5 = *(longlong **)(this + 0x2f8);
          if (plVar5 != (longlong *)0x0) {
            if (*(char *)((longlong)plVar5 + 0x11) == '\0') {
              uVar6 = (**(code **)(*plVar5 + 0x20))(plVar5,*(undefined4 *)(this + 800));
              uVar9 = (undefined4)uVar6;
              uVar10 = (undefined4)((ulonglong)uVar6 >> 0x20);
              uVar6 = (**(code **)(**(longlong **)(this + 0x2f8) + 0x20))
                                (*(longlong **)(this + 0x2f8),*(undefined4 *)(this + 0x328));
              uVar7 = (undefined4)uVar6;
              uVar8 = (undefined4)((ulonglong)uVar6 >> 0x20);
            }
            else {
              uVar6 = (**(code **)(*plVar5 + 0x20))();
              uVar7 = (undefined4)uVar6;
              uVar8 = (undefined4)((ulonglong)uVar6 >> 0x20);
              uVar6 = (**(code **)(**(longlong **)(this + 0x2f8) + 0x20))
                                (*(longlong **)(this + 0x2f8),*(undefined4 *)(this + 0x328));
              uVar9 = (undefined4)uVar6;
              uVar10 = (undefined4)((ulonglong)uVar6 >> 0x20);
            }
            (**(code **)(**(longlong **)(this + 0x2f8) + 0x80))
                      (*(longlong **)(this + 0x2f8),CONCAT44(uVar10,uVar9),CONCAT44(uVar8,uVar7));
          }
          plVar5 = *(longlong **)(this + 0x2f0);
          if (plVar5 != (longlong *)0x0) {
            if (*(char *)((longlong)plVar5 + 0x11) == '\0') {
              uVar6 = (**(code **)(*plVar5 + 0x20))(plVar5,*(undefined4 *)(this + 0x32c));
              uVar9 = (undefined4)uVar6;
              uVar10 = (undefined4)((ulonglong)uVar6 >> 0x20);
              uVar6 = (**(code **)(**(longlong **)(this + 0x2f0) + 0x20))
                                (*(longlong **)(this + 0x2f0),*(undefined4 *)(this + 0x324));
              uVar7 = (undefined4)uVar6;
              uVar8 = (undefined4)((ulonglong)uVar6 >> 0x20);
            }
            else {
              uVar6 = (**(code **)(*plVar5 + 0x20))();
              uVar7 = (undefined4)uVar6;
              uVar8 = (undefined4)((ulonglong)uVar6 >> 0x20);
              uVar6 = (**(code **)(**(longlong **)(this + 0x2f0) + 0x20))
                                (*(longlong **)(this + 0x2f0),*(undefined4 *)(this + 0x324));
              uVar9 = (undefined4)uVar6;
              uVar10 = (undefined4)((ulonglong)uVar6 >> 0x20);
            }
            (**(code **)(**(longlong **)(this + 0x2f0) + 0x80))
                      (*(longlong **)(this + 0x2f0),CONCAT44(uVar10,uVar9),CONCAT44(uVar8,uVar7));
          }
          RefreshCtrl(this);
        }
        goto LAB_180029ec6;
      }
    }
    UndoPanZoom(this);
  }
LAB_180029ec6:
  BVar4 = PtInRect((RECT *)(this + 0x2ac),local_res18[0]);
  if (BVar4 != 0) {
    plVar5 = (longlong *)**(longlong **)(this + 0x360);
    if (plVar5 != *(longlong **)(this + 0x360)) {
      do {
        (**(code **)(*(longlong *)plVar5[4] + 0x18))((longlong *)plVar5[4],local_res18[0]);
        if (*(char *)((longlong)plVar5 + 0x29) == '\0') {
          plVar2 = (longlong *)plVar5[2];
          if (*(char *)((longlong)plVar2 + 0x29) == '\0') {
            cVar1 = *(char *)(*plVar2 + 0x29);
            plVar5 = plVar2;
            plVar2 = (longlong *)*plVar2;
            while (cVar1 == '\0') {
              cVar1 = *(char *)(*plVar2 + 0x29);
              plVar5 = plVar2;
              plVar2 = (longlong *)*plVar2;
            }
          }
          else {
            cVar1 = *(char *)(plVar5[1] + 0x29);
            plVar3 = (longlong *)plVar5[1];
            plVar2 = plVar5;
            while ((plVar5 = plVar3, cVar1 == '\0' && (plVar2 == (longlong *)plVar5[2]))) {
              cVar1 = *(char *)(plVar5[1] + 0x29);
              plVar3 = (longlong *)plVar5[1];
              plVar2 = plVar5;
            }
          }
        }
      } while (plVar5 != *(longlong **)(this + 0x360));
    }
    InvalidateRect(*(HWND *)(this + 0x40),(RECT *)0x0,1);
  }
  SendMouseEvent(this,1,(CPoint *)local_res18);
  ChartDoPaintManage::LBottomUpDoPaint((ChartDoPaintManage *)(this + 0xd8),local_res18[0]);
  CWnd::Default((CWnd *)this);
  return;
}

