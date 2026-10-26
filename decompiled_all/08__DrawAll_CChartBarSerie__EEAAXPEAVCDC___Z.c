
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* private: virtual void __cdecl CChartBarSerie::DrawAll(class CDC * __ptr64) __ptr64 */

void __thiscall CChartBarSerie::DrawAll(CChartBarSerie *this,CDC *param_1)

{
  int *piVar1;
  int *piVar2;
  undefined4 *puVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  char cVar7;
  int iVar8;
  void *pvVar9;
  undefined8 *puVar10;
  undefined4 *puVar11;
  undefined1 auStack_f8 [32];
  undefined ***local_d8;
  int *local_d0;
  undefined4 local_c8;
  uint local_b8;
  uint local_b4;
  int local_b0;
  CDC *local_a8;
  undefined **local_a0;
  HGDIOBJ local_98;
  undefined **local_90;
  HGDIOBJ local_88;
  undefined8 local_80;
  int local_78;
  int iStack_74;
  int iStack_70;
  int iStack_6c;
  int local_68;
  int iStack_64;
  int iStack_60;
  int iStack_5c;
  tagRECT local_58;
  ulonglong local_48;
  
                    /* 0x1e770  1271  ?DrawAll@CChartBarSerie@@EEAAXPEAVCDC@@@Z */
  local_80 = 0xfffffffffffffffe;
  local_48 = DAT_180373300 ^ (ulonglong)auStack_f8;
  if (((this[0x48] != (CChartBarSerie)0x0) && (param_1 != (CDC *)0x0)) &&
     (*(longlong *)(param_1 + 8) != 0)) {
    local_a8 = param_1;
    RefreshStackedCache(this);
    local_b0 = GetMinorOffset(this);
    puVar10 = (undefined8 *)0x0;
    local_b4 = 0;
    local_b8 = 0;
    cVar7 = (**(code **)(*(longlong *)this + 0x68))(this,&local_b4,&local_b8);
    if (cVar7 != '\0') {
      local_58.left = *(LONG *)(this + 0x58);
      local_58.top = *(LONG *)(this + 0x5c);
      local_58.right = *(LONG *)(this + 0x60);
      local_58.bottom = *(LONG *)(this + 100);
      InflateRect(&local_58,-1,-1);
      if (local_b4 != 0) {
        local_b4 = local_b4 - 1;
      }
      iVar8 = (**(code **)(*(longlong *)this + 0x20))(this);
      if (local_b8 < iVar8 - 1U) {
        local_b8 = local_b8 + 1;
      }
      CDC::SetBkMode(param_1,1);
      CDC::IntersectClipRect(param_1,&local_58);
      CBrush::CBrush((CBrush *)&local_a0,*(ulong *)(this + 0x10c));
      CBrush::CBrush((CBrush *)&local_90,*(ulong *)(this + 0x4c));
      if ((this[0x150] != (CChartBarSerie)0x0) &&
         (pvVar9 = operator_new(0x30), pvVar9 != (void *)0x0)) {
        puVar10 = (undefined8 *)FUN_18001f0a0(pvVar9,param_1,&local_58);
      }
      FUN_18001a690(this + 0x188);
      *(uint *)(this + 0xc0) = local_b4;
      if (local_b4 <= local_b8) {
        do {
          GetBarRectangle(this,(uint)&local_68,*(int *)(this + 0xc0));
          iVar6 = iStack_5c;
          iVar5 = iStack_60;
          iVar4 = iStack_64;
          iVar8 = local_68;
          if (((local_68 != 0) || (iStack_60 != 0)) || ((iStack_64 != 0 || (iStack_5c != 0)))) {
            local_78 = local_68;
            iStack_74 = iStack_64;
            iStack_70 = iStack_60;
            iStack_6c = iStack_5c;
            local_c8 = *(undefined4 *)(this + 0xc0);
            local_d0 = &local_78;
            local_d8 = &local_a0;
            DrawBar(this,puVar10,local_a8,&local_90);
            piVar1 = *(int **)(this + 400);
            if ((&local_68 < piVar1) && (piVar2 = *(int **)(this + 0x188), piVar2 <= &local_68)) {
              if (piVar1 == *(int **)(this + 0x198)) {
                FUN_18001f750(this + 0x188);
              }
              puVar11 = (undefined4 *)
                        (((longlong)&local_68 - (longlong)piVar2 & 0xfffffffffffffff0U) +
                        *(longlong *)(this + 0x188));
              puVar3 = *(undefined4 **)(this + 400);
              if (puVar3 != (undefined4 *)0x0) {
                *puVar3 = *puVar11;
                puVar3[1] = puVar11[1];
                puVar3[2] = puVar11[2];
                puVar3[3] = puVar11[3];
              }
            }
            else {
              if (piVar1 == *(int **)(this + 0x198)) {
                FUN_18001f750(this + 0x188);
              }
              piVar1 = *(int **)(this + 400);
              if (piVar1 != (int *)0x0) {
                *piVar1 = iVar8;
                piVar1[1] = iVar4;
                piVar1[2] = iVar5;
                piVar1[3] = iVar6;
              }
            }
            *(longlong *)(this + 400) = *(longlong *)(this + 400) + 0x10;
          }
          *(int *)(this + 0xc0) = *(int *)(this + 0xc0) + 1;
        } while (*(uint *)(this + 0xc0) <= local_b8);
      }
      CDC::SelectClipRgn(local_a8,(CRgn *)0x0);
      DeleteObject(local_98);
      DeleteObject(local_88);
      if (puVar10 != (undefined8 *)0x0) {
        (**(code **)*puVar10)(puVar10,1);
      }
      local_90 = CBrush::vftable;
      CImageList::~CImageList((CImageList *)&local_90);
      local_a0 = CBrush::vftable;
      CImageList::~CImageList((CImageList *)&local_a0);
    }
  }
  return;
}

