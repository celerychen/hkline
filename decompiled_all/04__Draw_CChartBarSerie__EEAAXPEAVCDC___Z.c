
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* private: virtual void __cdecl CChartBarSerie::Draw(class CDC * __ptr64) __ptr64 */

void __thiscall CChartBarSerie::Draw(CChartBarSerie *this,CDC *param_1)

{
  int *piVar1;
  int *piVar2;
  undefined4 *puVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  void *pvVar9;
  undefined8 *puVar10;
  undefined4 *puVar11;
  undefined1 auStack_f8 [32];
  undefined ***local_d8;
  int *local_d0;
  undefined4 local_c8;
  int local_b8;
  CDC *local_b0;
  undefined **local_a8;
  HGDIOBJ local_a0;
  undefined **local_98;
  HGDIOBJ local_90;
  undefined8 local_88;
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
  
                    /* 0x1e490  1248  ?Draw@CChartBarSerie@@EEAAXPEAVCDC@@@Z */
  local_88 = 0xfffffffffffffffe;
  local_48 = DAT_180373300 ^ (ulonglong)auStack_f8;
  if (((this[0x48] != (CChartBarSerie)0x0) && (param_1 != (CDC *)0x0)) &&
     (*(longlong *)(param_1 + 8) != 0)) {
    local_b0 = param_1;
    RefreshStackedCache(this);
    local_b8 = GetMinorOffset(this);
    local_58.left = *(LONG *)(this + 0x58);
    local_58.top = *(LONG *)(this + 0x5c);
    local_58.right = *(LONG *)(this + 0x60);
    local_58.bottom = *(LONG *)(this + 100);
    InflateRect(&local_58,-1,-1);
    CDC::SetBkMode(param_1,1);
    CDC::IntersectClipRect(param_1,&local_58);
    CBrush::CBrush((CBrush *)&local_a8,*(ulong *)(this + 0x10c));
    CBrush::CBrush((CBrush *)&local_98,*(ulong *)(this + 0x4c));
    puVar10 = (undefined8 *)0x0;
    if (this[0x150] != (CChartBarSerie)0x0) {
      pvVar9 = operator_new(0x30);
      if (pvVar9 != (void *)0x0) {
        puVar10 = (undefined8 *)FUN_18001f0a0(pvVar9,param_1,&local_58);
      }
    }
    FUN_18001a690(this + 0x188);
    uVar8 = (**(code **)(*(longlong *)this + 0x20))(this);
    if (*(uint *)(this + 0xc0) < uVar8) {
      do {
        GetBarRectangle(this,(uint)&local_68,*(int *)(this + 0xc0));
        iVar7 = iStack_5c;
        iVar6 = iStack_60;
        iVar5 = iStack_64;
        iVar4 = local_68;
        if (((local_68 != 0) || (iStack_60 != 0)) || ((iStack_64 != 0 || (iStack_5c != 0)))) {
          local_78 = local_68;
          iStack_74 = iStack_64;
          iStack_70 = iStack_60;
          iStack_6c = iStack_5c;
          local_c8 = *(undefined4 *)(this + 0xc0);
          local_d0 = &local_78;
          local_d8 = &local_a8;
          DrawBar(this,puVar10,local_b0,&local_98);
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
              *piVar1 = iVar4;
              piVar1[1] = iVar5;
              piVar1[2] = iVar6;
              piVar1[3] = iVar7;
            }
          }
          *(longlong *)(this + 400) = *(longlong *)(this + 400) + 0x10;
        }
        *(int *)(this + 0xc0) = *(int *)(this + 0xc0) + 1;
        uVar8 = (**(code **)(*(longlong *)this + 0x20))(this);
      } while (*(uint *)(this + 0xc0) < uVar8);
    }
    CDC::SelectClipRgn(local_b0,(CRgn *)0x0);
    DeleteObject(local_a0);
    DeleteObject(local_90);
    if (puVar10 != (undefined8 *)0x0) {
      (**(code **)*puVar10)(puVar10,1);
    }
    local_98 = CBrush::vftable;
    CImageList::~CImageList((CImageList *)&local_98);
    local_a8 = CBrush::vftable;
    CImageList::~CImageList((CImageList *)&local_a8);
  }
  return;
}

