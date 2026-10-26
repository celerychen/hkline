
/* WARNING: Removing unreachable block (ram,0x00018002b3e1) */
/* protected: virtual void __cdecl CChartCtrl::DrawChart(class CDC * __ptr64,class CRect) __ptr64 */

void __thiscall CChartCtrl::DrawChart(CChartCtrl *this,CDC *param_1,CRect *param_3)

{
  char cVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  longlong *plVar4;
  longlong *plVar5;
  CPen *pCVar6;
  CChartCtrl *pCVar7;
  longlong *plVar8;
  CChartCtrl *pCVar9;
  longlong lVar10;
  longlong lVar11;
  undefined4 local_68;
  undefined4 uStack_64;
  int iStack_60;
  int iStack_5c;
  undefined **local_58;
  HGDIOBJ local_50;
  CDC local_48 [4];
  int local_44;
  undefined8 local_40;
  
                    /* 0x2b0b0  1327  ?DrawChart@CChartCtrl@@MEAAXPEAVCDC@@VCRect@@@Z */
  local_40 = 0xfffffffffffffffe;
  *(undefined4 *)(this + 0x2ac) = *(undefined4 *)param_3;
  *(undefined4 *)(this + 0x2b0) = *(undefined4 *)(param_3 + 4);
  *(undefined4 *)(this + 0x2b4) = *(undefined4 *)(param_3 + 8);
  *(undefined4 *)(this + 0x2b8) = *(undefined4 *)(param_3 + 0xc);
  CChartTitle::GetSize(*(CChartTitle **)(this + 0x308),local_48);
  uVar2 = *(undefined4 *)(param_3 + 4);
  uVar3 = *(undefined4 *)(param_3 + 8);
  iStack_5c = *(int *)(param_3 + 0xc);
  *(int *)(param_3 + 4) = *(int *)(param_3 + 4) + local_44;
  lVar10 = *(longlong *)(this + 0x308);
  *(undefined4 *)(lVar10 + 0xa4) = *(undefined4 *)param_3;
  *(undefined4 *)(lVar10 + 0xa8) = uVar2;
  *(undefined4 *)(lVar10 + 0xac) = uVar3;
  *(int *)(lVar10 + 0xb0) = local_44;
  CChartTitle::Draw(*(CChartTitle **)(this + 0x308),param_1);
  CChartLegend::ClipArea(*(CChartLegend **)(this + 0x300),param_3,param_1);
  pCVar7 = this + 0x2e0;
  lVar11 = 4;
  lVar10 = 4;
  pCVar9 = pCVar7;
  do {
    if (*(CChartAxis **)pCVar9 != (CChartAxis *)0x0) {
      CChartAxis::SetAxisSize(*(CChartAxis **)pCVar9,param_3,(CRect *)(this + 0x2ac));
      CChartAxis::Recalculate(*(CChartAxis **)pCVar9);
      local_68 = *(undefined4 *)param_3;
      uStack_64 = *(undefined4 *)(param_3 + 4);
      iStack_60 = *(int *)(param_3 + 8);
      iStack_5c = *(int *)(param_3 + 0xc);
      CChartAxis::ClipMargin(*(CChartAxis **)pCVar9,&local_68,this + 0x2ac,param_1);
    }
    pCVar9 = pCVar9 + 8;
    lVar10 = lVar10 + -1;
  } while (lVar10 != 0);
  do {
    if (*(CChartAxis **)pCVar7 != (CChartAxis *)0x0) {
      CChartAxis::SetAxisSize(*(CChartAxis **)pCVar7,param_3,(CRect *)(this + 0x2ac));
      CChartAxis::Recalculate(*(CChartAxis **)pCVar7);
      (**(code **)(**(longlong **)pCVar7 + 0x98))();
    }
    pCVar7 = pCVar7 + 8;
    lVar11 = lVar11 + -1;
  } while (lVar11 != 0);
  CPen::CPen((CPen *)&local_58,0,0,*(ulong *)(this + 0x2a4));
  pCVar6 = CDC::SelectObject(param_1,(CPen *)&local_58);
  if (this[0x398] != (CChartCtrl)0x0) {
    CDC::MoveTo(param_1,(int)&local_68,*(int *)(this + 0x2ac));
    CDC::LineTo(param_1,*(int *)(this + 0x2b4),*(int *)(this + 0x2b0));
    CDC::LineTo(param_1,*(int *)(this + 0x2b4),*(int *)(this + 0x2b8));
    CDC::LineTo(param_1,*(int *)(this + 0x2ac),*(int *)(this + 0x2b8));
    CDC::LineTo(param_1,*(int *)(this + 0x2ac),*(int *)(this + 0x2b0));
  }
  CDC::SelectObject(param_1,pCVar6);
  DeleteObject(local_50);
  plVar8 = (longlong *)**(longlong **)(this + 0x2c8);
  if (plVar8 != *(longlong **)(this + 0x2c8)) {
    do {
      uVar2 = *(undefined4 *)(this + 0x2b0);
      iStack_60 = *(int *)(this + 0x2b4);
      iStack_5c = *(int *)(this + 0x2b8);
      plVar4 = (longlong *)plVar8[4];
      *(undefined4 *)(plVar4 + 0xb) = *(undefined4 *)(this + 0x2ac);
      *(undefined4 *)((longlong)plVar4 + 0x5c) = uVar2;
      *(int *)(plVar4 + 0xc) = iStack_60 + 1;
      *(int *)((longlong)plVar4 + 100) = iStack_5c + 1;
      (**(code **)(*plVar4 + 0x80))(plVar4,param_1);
      if (*(char *)((longlong)plVar8 + 0x29) == '\0') {
        plVar4 = (longlong *)plVar8[2];
        if (*(char *)((longlong)plVar4 + 0x29) == '\0') {
          cVar1 = *(char *)(*plVar4 + 0x29);
          plVar8 = plVar4;
          plVar4 = (longlong *)*plVar4;
          while (cVar1 == '\0') {
            cVar1 = *(char *)(*plVar4 + 0x29);
            plVar8 = plVar4;
            plVar4 = (longlong *)*plVar4;
          }
        }
        else {
          cVar1 = *(char *)(plVar8[1] + 0x29);
          plVar5 = (longlong *)plVar8[1];
          plVar4 = plVar8;
          while ((plVar8 = plVar5, cVar1 == '\0' && (plVar4 == (longlong *)plVar8[2]))) {
            cVar1 = *(char *)(plVar8[1] + 0x29);
            plVar5 = (longlong *)plVar8[1];
            plVar4 = plVar8;
          }
        }
      }
    } while (plVar8 != *(longlong **)(this + 0x2c8));
  }
  CDC::IntersectClipRect(param_1,(tagRECT *)(this + 0x2ac));
  if (*(longlong *)(this + 0x3b0) != *(longlong *)(this + 0x3b8)) {
    *(longlong *)(this + 0x3b8) = *(longlong *)(this + 0x3b0);
  }
  plVar8 = (longlong *)**(longlong **)(this + 0x2c8);
  if (plVar8 != *(longlong **)(this + 0x2c8)) {
    do {
      (**(code **)(*(longlong *)plVar8[4] + 0x88))();
      if (*(char *)((longlong)plVar8 + 0x29) == '\0') {
        plVar4 = (longlong *)plVar8[2];
        if (*(char *)((longlong)plVar4 + 0x29) == '\0') {
          cVar1 = *(char *)(*plVar4 + 0x29);
          plVar8 = plVar4;
          plVar4 = (longlong *)*plVar4;
          while (cVar1 == '\0') {
            cVar1 = *(char *)(*plVar4 + 0x29);
            plVar8 = plVar4;
            plVar4 = (longlong *)*plVar4;
          }
        }
        else {
          cVar1 = *(char *)(plVar8[1] + 0x29);
          plVar5 = (longlong *)plVar8[1];
          plVar4 = plVar8;
          while ((plVar8 = plVar5, cVar1 == '\0' && (plVar4 == (longlong *)plVar8[2]))) {
            cVar1 = *(char *)(plVar8[1] + 0x29);
            plVar5 = (longlong *)plVar8[1];
            plVar4 = plVar8;
          }
        }
      }
    } while (plVar8 != *(longlong **)(this + 0x2c8));
  }
  CDC::SelectClipRgn(param_1,(CRgn *)0x0);
  CChartLegend::Draw(*(CChartLegend **)(this + 0x300),param_1);
  local_58 = CPen::vftable;
  CImageList::~CImageList((CImageList *)&local_58);
  return;
}

