
/* protected: virtual void __cdecl CChartCandlestickSerie::Draw(class CDC * __ptr64) __ptr64 */

void __thiscall CChartCandlestickSerie::Draw(CChartCandlestickSerie *this,CDC *param_1)

{
  undefined8 *puVar1;
  undefined4 *puVar2;
  longlong lVar3;
  char cVar4;
  uint uVar5;
  HBRUSH pHVar6;
  HPEN pHVar7;
  ulonglong uVar8;
  undefined4 local_res8 [2];
  undefined4 local_res18 [2];
  int local_res20;
  undefined8 local_68;
  undefined8 uStack_60;
  undefined4 local_58;
  undefined4 uStack_54;
  undefined4 uStack_50;
  undefined4 uStack_4c;
  undefined4 local_48;
  undefined4 uStack_44;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  
                    /* 0x1feb0  1249  ?Draw@CChartCandlestickSerie@@MEAAXPEAVCDC@@@Z */
  if (this[0x48] != (CChartCandlestickSerie)0x0) {
    local_res18[0] = 0;
    local_res8[0] = 0;
    cVar4 = (**(code **)(*(longlong *)this + 0x68))(this,local_res18,local_res8);
    if (((cVar4 != '\0') && (param_1 != (CDC *)0x0)) && (*(longlong *)(param_1 + 8) != 0)) {
      pHVar6 = CreateSolidBrush(*(COLORREF *)(this + 0x50));
      CGdiObject::Attach((CGdiObject *)(this + 0x100),pHVar6);
      pHVar7 = CreatePen(0,1,*(COLORREF *)(this + 0x4c));
      CGdiObject::Attach((CGdiObject *)(this + 0x110),pHVar7);
      pHVar7 = CreatePen(0,1,*(COLORREF *)(this + 0xfc));
      CGdiObject::Attach((CGdiObject *)(this + 0x120),pHVar7);
      pHVar7 = CreatePen(0,1,*(COLORREF *)(this + 0x50));
      CGdiObject::Attach((CGdiObject *)(this + 0x130),pHVar7);
      pHVar6 = CreateSolidBrush(*(COLORREF *)(this + 0x4c));
      CGdiObject::Attach((CGdiObject *)(this + 0x140),pHVar6);
      pHVar6 = CreateSolidBrush(*(COLORREF *)(this + 0xfc));
      CGdiObject::Attach((CGdiObject *)(this + 0x150),pHVar6);
      local_res20 = CDC::SetBkMode(param_1,1);
      CDC::IntersectClipRect(param_1,(tagRECT *)(this + 0x58));
      uVar5 = (**(code **)(*(longlong *)this + 0x20))(this);
      if (*(uint *)(this + 0xc0) < uVar5) {
        do {
          uVar8 = (ulonglong)*(uint *)(this + 0xc0);
          lVar3 = *(longlong *)(this + 0xa0);
          puVar1 = (undefined8 *)(lVar3 + uVar8 * 0x30);
          local_68 = *puVar1;
          uStack_60 = puVar1[1];
          puVar2 = (undefined4 *)(lVar3 + 0x10 + uVar8 * 0x30);
          local_58 = *puVar2;
          uStack_54 = puVar2[1];
          uStack_50 = puVar2[2];
          uStack_4c = puVar2[3];
          puVar2 = (undefined4 *)(lVar3 + 0x20 + uVar8 * 0x30);
          local_48 = *puVar2;
          uStack_44 = puVar2[1];
          uStack_40 = puVar2[2];
          uStack_3c = puVar2[3];
          DrawCandleStick(this,param_1,&local_68);
          *(int *)(this + 0xc0) = *(int *)(this + 0xc0) + 1;
          uVar5 = (**(code **)(*(longlong *)this + 0x20))(this);
        } while (*(uint *)(this + 0xc0) < uVar5);
      }
      CDC::SetBkMode(param_1,local_res20);
      CDC::SelectClipRgn(param_1,(CRgn *)0x0);
      CGdiObject::DeleteObject((CGdiObject *)(this + 0x140));
      CGdiObject::DeleteObject((CGdiObject *)(this + 0x150));
      CGdiObject::DeleteObject((CGdiObject *)(this + 0x110));
      CGdiObject::DeleteObject((CGdiObject *)(this + 0x120));
      CGdiObject::DeleteObject((CGdiObject *)(this + 0x100));
      CGdiObject::DeleteObject((CGdiObject *)(this + 0x130));
    }
  }
  return;
}

