
/* protected: virtual void __cdecl CChartAxis::Draw(class CDC * __ptr64) __ptr64 */

void __thiscall CChartAxis::Draw(CChartAxis *this,CDC *param_1)

{
  ulonglong uVar1;
  double dVar2;
  char cVar3;
  bool bVar4;
  undefined4 uVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  CPen *pCVar9;
  undefined8 uVar10;
  int iVar11;
  uint uVar12;
  CChartAxis *pCVar13;
  uint uVar14;
  double dVar15;
  double local_res8;
  undefined **local_70;
  undefined8 local_68;
  undefined **local_60 [7];
  
                    /* 0xa680  1246  ?Draw@CChartAxis@@MEAAXPEAVCDC@@@Z */
  if (this[0x18] == (CChartAxis)0x0) {
    return;
  }
  if (param_1 == (CDC *)0x0) {
    return;
  }
  if (*(longlong *)(param_1 + 8) == 0) {
    return;
  }
  CPen::CPen((CPen *)local_60,0,0,*(ulong *)(this + 0xcc));
  local_68 = 0;
  local_70 = CFont::vftable;
  pCVar13 = this + 0xa0;
  if (0xf < *(ulonglong *)(this + 0xb8)) {
    pCVar13 = *(CChartAxis **)pCVar13;
  }
  CFont::CreatePointFont((CFont *)&local_70,*(int *)(this + 0x9c),(char *)pCVar13,param_1);
  pCVar9 = CDC::SelectObject(param_1,(CPen *)local_60);
  uVar10 = (**(code **)(*(longlong *)param_1 + 0x60))(param_1,&local_70);
  uVar5 = (**(code **)(*(longlong *)param_1 + 0x70))(param_1,*(undefined4 *)(this + 200));
  iVar6 = CDC::SetBkMode(param_1,1);
  if (this[0x10] == (CChartAxis)0x0) {
    if (this[0x1a] == (CChartAxis)0x0) {
      iVar7 = *(int *)(this + 0x54) + -1;
    }
    else {
      iVar7 = *(int *)(this + 0x4c) + 1;
    }
    if (this[0x19] == (CChartAxis)0x0) goto LAB_18000a7de;
    CDC::MoveTo(param_1,(int)&local_res8,iVar7);
    iVar11 = *(int *)(this + 0x48);
  }
  else {
    if (this[0x1a] == (CChartAxis)0x0) {
      iVar11 = *(int *)(this + 0x50);
    }
    else {
      iVar11 = *(int *)(this + 0x58);
    }
    if (this[0x19] == (CChartAxis)0x0) goto LAB_18000a7de;
    CDC::MoveTo(param_1,(int)&local_res8,*(int *)(this + 0x44));
    iVar7 = *(int *)(this + 0x48);
  }
  CDC::LineTo(param_1,iVar7,iVar11);
LAB_18000a7de:
  DrawLabel(this,param_1);
  CChartGrid::ClearTicks(*(CChartGrid **)(this + 0x60));
  cVar3 = (**(code **)(*(longlong *)this + 0x18))(this,param_1);
  if ((cVar3 == '\0') && (bVar4 = DrawMultiAxis(this,param_1), !bVar4)) {
    if (*(double *)(this + 0x20) == *(double *)(this + 0x28)) {
      DrawTick(this,param_1,*(double *)(this + 0x28),0,-1);
    }
    else {
      local_res8 = (double)(**(code **)(*(longlong *)this + 0x28))(this);
      dVar2 = DAT_18027d158;
      uVar1 = DAT_18027c680;
      do {
        if ((local_res8 < *(double *)(this + 0x28)) || (*(double *)(this + 0x20) < local_res8)) {
          uVar14 = 0xffffffff;
        }
        else {
          uVar14 = 0xffffffff;
          if (*(longlong *)(this + 0x130) != 0) {
            uVar12 = 0;
            iVar7 = (**(code **)(**(longlong **)(this + 0x130) + 0x20))();
            uVar14 = 0xffffffff;
            if (iVar7 != 0) {
              do {
                dVar15 = (double)(**(code **)(**(longlong **)(this + 0x130) + 8))
                                           (*(longlong **)(this + 0x130),uVar12);
                uVar14 = uVar12;
                if ((double)((ulonglong)(local_res8 - dVar15) & uVar1) <= dVar2) break;
                uVar12 = uVar12 + 1;
                uVar8 = (**(code **)(**(longlong **)(this + 0x130) + 0x20))();
                uVar14 = 0xffffffff;
              } while (uVar12 < uVar8);
            }
          }
        }
        DrawTick(this,param_1,local_res8,uVar14,-1);
        cVar3 = (**(code **)(*(longlong *)this + 0x30))(this,local_res8,&local_res8);
      } while (cVar3 != '\0');
    }
  }
  CChartGrid::Draw(*(CChartGrid **)(this + 0x60),param_1);
  CDC::SelectObject(param_1,pCVar9);
  CGdiObject::DeleteObject((CGdiObject *)local_60);
  (**(code **)(*(longlong *)param_1 + 0x60))(param_1,uVar10);
  CGdiObject::DeleteObject((CGdiObject *)&local_70);
  (**(code **)(*(longlong *)param_1 + 0x70))(param_1,uVar5);
  CDC::SetBkMode(param_1,iVar6);
  local_70 = CFont::vftable;
  CImageList::~CImageList((CImageList *)&local_70);
  local_60[0] = CPen::vftable;
  CImageList::~CImageList((CImageList *)local_60);
  return;
}

