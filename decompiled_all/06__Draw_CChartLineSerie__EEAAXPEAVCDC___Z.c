
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* private: virtual void __cdecl CChartLineSerie::Draw(class CDC * __ptr64) __ptr64 */

void __thiscall CChartLineSerie::Draw(CChartLineSerie *this,CDC *param_1)

{
  longlong lVar1;
  bool bVar2;
  int iVar3;
  HPEN pHVar4;
  CPen *pCVar5;
  ulonglong uVar6;
  undefined1 auStackY_a8 [32];
  int local_78 [2];
  undefined **local_70;
  HGDIOBJ local_68;
  double local_60;
  double local_58;
  undefined8 local_48;
  tagRECT local_40;
  ulonglong local_30;
  
                    /* 0x4f720  1256  ?Draw@CChartLineSerie@@EEAAXPEAVCDC@@@Z */
  local_48 = 0xfffffffffffffffe;
  local_30 = DAT_180373300 ^ (ulonglong)auStackY_a8;
  if (this[0x48] != (CChartLineSerie)0x0) {
    if ((this[0x49] == (CChartLineSerie)0x0) && (this[0x100] == (CChartLineSerie)0x0)) {
      if ((param_1 != (CDC *)0x0) && (*(longlong *)(param_1 + 8) != 0)) {
        local_68 = (HGDIOBJ)0x0;
        local_70 = CPen::vftable;
        if (*(uint *)(this + 0xfc) == 0) {
          pHVar4 = CreatePen(0,*(DWORD *)(this + 0xf8),*(COLORREF *)(this + 0x4c));
        }
        else {
          local_40.left = 0;
          local_40.top = *(LONG *)(this + 0x4c);
          pHVar4 = ExtCreatePen(*(uint *)(this + 0xfc) | 0x10000,*(DWORD *)(this + 0xf8),
                                (LOGBRUSH *)&local_40,0,(DWORD *)0x0);
        }
        CGdiObject::Attach((CGdiObject *)&local_70,pHVar4);
        CDC::SetBkMode(param_1,1);
        lVar1 = *(longlong *)(this + 8);
        local_40.left = *(LONG *)(lVar1 + 0x2ac);
        local_40.top = *(LONG *)(lVar1 + 0x2b0);
        local_40.right = *(LONG *)(lVar1 + 0x2b4);
        local_40.bottom = *(LONG *)(lVar1 + 0x2b8);
        CDC::IntersectClipRect(param_1,&local_40);
        pCVar5 = CDC::SelectObject(param_1,(CPen *)&local_70);
        iVar3 = (**(code **)(*(longlong *)this + 0x20))(this);
        if (*(uint *)(this + 0xc0) < iVar3 - 1U) {
          do {
            uVar6 = (ulonglong)*(uint *)(this + 0xc0);
            lVar1 = *(longlong *)(this + 0xa0);
            local_60 = *(double *)(lVar1 + uVar6 * 0x18);
            local_58 = *(double *)(lVar1 + 8 + uVar6 * 0x18);
            if (local_58 != DAT_180372788) {
              local_78[0] = 0;
              local_78[1] = 0;
              bVar2 = CChartSerie::ValueToScreen
                                ((CChartSerie *)this,local_60,local_58,(CPoint *)local_78,
                                 *(void **)(lVar1 + 0x10 + uVar6 * 0x18),*(int *)(this + 0x74));
              if (bVar2) {
                CDC::MoveTo(param_1,(int)&local_40,local_78[0]);
                uVar6 = (ulonglong)(*(int *)(this + 0xc0) + 1);
                lVar1 = *(longlong *)(this + 0xa0);
                local_60 = *(double *)(lVar1 + uVar6 * 0x18);
                local_58 = *(double *)(lVar1 + 8 + uVar6 * 0x18);
                bVar2 = CChartSerie::ValueToScreen
                                  ((CChartSerie *)this,local_60,local_58,(CPoint *)local_78,
                                   *(void **)(lVar1 + 0x10 + uVar6 * 0x18),*(int *)(this + 0x74));
                if (bVar2) {
                  CDC::LineTo(param_1,local_78[0],local_78[1]);
                }
              }
            }
            *(int *)(this + 0xc0) = *(int *)(this + 0xc0) + 1;
            iVar3 = (**(code **)(*(longlong *)this + 0x20))(this);
          } while (*(uint *)(this + 0xc0) < iVar3 - 1U);
        }
        CDC::SelectClipRgn(param_1,(CRgn *)0x0);
        CDC::SelectObject(param_1,pCVar5);
        DeleteObject(local_68);
        local_70 = CPen::vftable;
        CImageList::~CImageList((CImageList *)&local_70);
      }
    }
    else {
      (**(code **)(*(longlong *)this + 0x80))();
    }
  }
  return;
}

