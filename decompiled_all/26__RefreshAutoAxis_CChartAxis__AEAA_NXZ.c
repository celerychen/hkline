
/* private: bool __cdecl CChartAxis::RefreshAutoAxis(void) __ptr64 */

bool __thiscall CChartAxis::RefreshAutoAxis(CChartAxis *this)

{
  longlong lVar1;
  longlong *plVar2;
  double local_res8;
  double local_res10;
  double local_res18;
  double local_res20;
  
                    /* 0x9d10  3756  ?RefreshAutoAxis@CChartAxis@@AEAA_NXZ */
  if (*(CChartScrollBar **)(this + 0x108) != (CChartScrollBar *)0x0) {
    CChartScrollBar::Refresh(*(CChartScrollBar **)(this + 0x108));
  }
  if (*(int *)(this + 0x14) != 0) {
    local_res8 = 0.0;
    local_res10 = 0.0;
    if (*(int *)(this + 0x14) == 1) {
      (**(code **)(*(longlong *)this + 0x88))(this,&local_res8,&local_res10);
    }
    if (*(int *)(this + 0x14) == 2) {
      local_res8 = 0.0;
      local_res10 = 0.0;
      local_res18 = 0.0;
      local_res20 = 0.0;
      plVar2 = (longlong *)**(longlong **)(this + 0xd8);
      if (plVar2 != *(longlong **)(this + 0xd8)) {
        lVar1 = *(longlong *)plVar2[2];
        if (this[0x10] == (CChartAxis)0x0) {
          (**(code **)(lVar1 + 0x48))((longlong *)plVar2[2],&local_res8,&local_res10);
        }
        else {
          (**(code **)(lVar1 + 0x40))();
        }
      }
      if (plVar2 != (longlong *)*(longlong *)(this + 0xd8)) {
        do {
          lVar1 = *(longlong *)plVar2[2];
          if (this[0x10] == (CChartAxis)0x0) {
            (**(code **)(lVar1 + 0x48))((longlong *)plVar2[2],&local_res18,&local_res20);
          }
          else {
            (**(code **)(lVar1 + 0x40))();
          }
          if (local_res18 < local_res8) {
            local_res8 = local_res18;
          }
          if (local_res10 < local_res20) {
            local_res10 = local_res20;
          }
          plVar2 = (longlong *)*plVar2;
        } while (plVar2 != (longlong *)*(longlong *)(this + 0xd8));
      }
    }
    if ((local_res10 != *(double *)(this + 0x20)) || (local_res8 != *(double *)(this + 0x28))) {
      *(double *)(this + 0x30) = local_res8;
      *(double *)(this + 0x28) = local_res8;
      *(double *)(this + 0x38) = local_res10;
      *(double *)(this + 0x20) = local_res10;
      if ((local_res8 == 0.0) && (local_res10 == 0.0)) {
        FUN_180012c50(this + 0x160);
      }
      if (*(CChartScrollBar **)(this + 0x108) != (CChartScrollBar *)0x0) {
        CChartScrollBar::Refresh(*(CChartScrollBar **)(this + 0x108));
      }
      CChartCtrl::RefreshCtrl(*(CChartCtrl **)(this + 8));
    }
  }
  return false;
}

