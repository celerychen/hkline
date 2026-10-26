
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* private: virtual void __cdecl CChartSurfaceSerie::DrawAll(class CDC * __ptr64) __ptr64 */

void __thiscall CChartSurfaceSerie::DrawAll(CChartSurfaceSerie *this,CDC *param_1)

{
  code *pcVar1;
  char cVar2;
  int iVar3;
  long lVar4;
  HBRUSH pHVar5;
  POINT PVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  int iVar9;
  POINT *pPVar10;
  POINT *pPVar11;
  POINT *pPVar12;
  POINT *pPVar13;
  longlong lVar14;
  longlong lVar15;
  uint uVar16;
  ulonglong uVar17;
  undefined1 auStackY_f8 [32];
  POINT local_c8;
  uint local_c0;
  uint local_bc;
  POINT *local_b8;
  POINT *local_b0;
  POINT *local_a8;
  undefined **local_98;
  HGDIOBJ local_90;
  CBrush *local_88;
  CDC *local_80;
  double local_78;
  double local_70;
  undefined8 local_68;
  undefined8 local_60;
  tagRECT local_58;
  ulonglong local_48;
  
                    /* 0x5c560  1278  ?DrawAll@CChartSurfaceSerie@@EEAAXPEAVCDC@@@Z */
  local_60 = 0xfffffffffffffffe;
  local_48 = DAT_180373300 ^ (ulonglong)auStackY_f8;
  if (this[0x48] == (CChartSurfaceSerie)0x0) {
    return;
  }
  iVar9 = 0;
  local_bc = 0;
  local_c0 = 0;
  local_80 = param_1;
  cVar2 = (**(code **)(*(longlong *)this + 0x68))(this,&local_bc);
  if (cVar2 == '\0') {
    return;
  }
  if (local_bc != 0) {
    local_bc = local_bc - 1;
  }
  iVar3 = (**(code **)(*(longlong *)this + 0x20))(this);
  if (local_c0 < iVar3 - 1U) {
    local_c0 = local_c0 + 1;
  }
  local_b8 = (POINT *)0x0;
  local_b0 = (POINT *)0x0;
  local_a8 = (POINT *)0x0;
  local_90 = (HGDIOBJ)0x0;
  local_98 = CBrush::vftable;
  if (*(int *)(this + 0xf8) == 0) {
    pHVar5 = CreateSolidBrush(*(COLORREF *)(this + 0x4c));
  }
  else {
    switch(*(int *)(this + 0xf8)) {
    case 1:
      iVar9 = 2;
      break;
    case 2:
      iVar9 = 3;
      break;
    case 3:
      iVar9 = 4;
      break;
    case 4:
      iVar9 = 5;
      break;
    case 5:
      iVar9 = 0;
      break;
    case 6:
      iVar9 = 1;
    }
    pHVar5 = CreateHatchBrush(iVar9,*(COLORREF *)(this + 0x4c));
  }
  CGdiObject::Attach((CGdiObject *)&local_98,pHVar5);
  local_88 = CDC::SelectObject(param_1,(CBrush *)&local_98);
  local_c8.x = 0;
  local_c8.y = 0;
  FUN_18005cff0(&local_b8,1);
  if (local_b0 != (POINT *)0x0) {
    *local_b0 = local_c8;
  }
  pPVar10 = local_b0 + 1;
  uVar17 = (ulonglong)(int)local_bc;
  pPVar11 = local_a8;
  pPVar12 = local_b8;
  local_b0 = pPVar10;
  if (local_bc <= local_c0) {
    lVar15 = uVar17 * 0x18;
    do {
      lVar14 = *(longlong *)(this + 0xa0);
      local_78 = *(double *)(lVar15 + lVar14);
      local_70 = *(double *)(lVar15 + 8 + lVar14);
      local_68 = *(undefined8 *)(lVar15 + 0x10 + lVar14);
      if (local_70 != DAT_180372788) {
        CChartSerie::ValueToScreen
                  ((CChartSerie *)this,local_78,local_70,(CPoint *)&local_c8,(void *)0x0,-1);
        if ((&local_c8 < pPVar10) && (pPVar12 <= &local_c8)) {
          lVar14 = (longlong)&local_c8 - (longlong)pPVar12;
          if (pPVar10 == pPVar11) {
            uVar7 = (longlong)pPVar10 - (longlong)pPVar12 >> 3;
            if (0x1ffffffffffffffe < uVar7) {
              std::_Xlength_error("vector<T> too long");
              pcVar1 = (code *)swi(3);
              (*pcVar1)();
              return;
            }
            uVar7 = uVar7 + 1;
            uVar8 = (longlong)pPVar11 - (longlong)pPVar12 >> 3;
            if (uVar8 < uVar7) {
              if (0x1fffffffffffffff - (uVar8 >> 1) < uVar8) {
                uVar8 = 0;
              }
              else {
                uVar8 = uVar8 + (uVar8 >> 1);
              }
              if (uVar8 < uVar7) {
                uVar8 = uVar7;
              }
              FUN_18005cff0(&local_b8,uVar8);
              pPVar10 = local_b0;
              pPVar11 = local_a8;
              pPVar12 = local_b8;
            }
          }
          if (pPVar10 != (POINT *)0x0) {
            *pPVar10 = pPVar12[lVar14 >> 3];
          }
        }
        else {
          if (pPVar10 == pPVar11) {
            uVar7 = (longlong)pPVar10 - (longlong)pPVar12 >> 3;
            if (0x1ffffffffffffffe < uVar7) {
              std::_Xlength_error("vector<T> too long");
              pcVar1 = (code *)swi(3);
              (*pcVar1)();
              return;
            }
            uVar7 = uVar7 + 1;
            uVar8 = (longlong)pPVar11 - (longlong)pPVar12 >> 3;
            if (uVar8 < uVar7) {
              if (0x1fffffffffffffff - (uVar8 >> 1) < uVar8) {
                uVar8 = 0;
              }
              else {
                uVar8 = uVar8 + (uVar8 >> 1);
              }
              if (uVar8 < uVar7) {
                uVar8 = uVar7;
              }
              FUN_18005cff0(&local_b8,uVar8);
              pPVar10 = local_b0;
              pPVar11 = local_a8;
              pPVar12 = local_b8;
            }
          }
          if (pPVar10 != (POINT *)0x0) {
            *pPVar10 = local_c8;
          }
        }
        pPVar10 = pPVar10 + 1;
        local_b0 = pPVar10;
      }
      uVar16 = (int)uVar17 + 1;
      uVar17 = (ulonglong)uVar16;
      lVar15 = lVar15 + 0x18;
      param_1 = local_80;
    } while (uVar16 <= local_c0);
  }
  pPVar13 = pPVar12;
  if ((&local_c8 < pPVar10) && (pPVar12 <= &local_c8)) {
    if (pPVar10 == pPVar11) {
      uVar17 = (longlong)pPVar10 - (longlong)pPVar12 >> 3;
      if (0x1ffffffffffffffe < uVar17) {
        std::_Xlength_error("vector<T> too long");
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      uVar17 = uVar17 + 1;
      uVar7 = (longlong)pPVar11 - (longlong)pPVar12 >> 3;
      if (uVar7 < uVar17) {
        if (0x1fffffffffffffff - (uVar7 >> 1) < uVar7) {
          uVar7 = 0;
        }
        else {
          uVar7 = uVar7 + (uVar7 >> 1);
        }
        if (uVar7 < uVar17) {
          uVar7 = uVar17;
        }
        FUN_18005cff0(&local_b8,uVar7);
        pPVar10 = local_b0;
        pPVar13 = local_b8;
      }
    }
    if (pPVar10 == (POINT *)0x0) goto LAB_18005c9ad;
    PVar6 = pPVar13[(longlong)&local_c8 - (longlong)pPVar12 >> 3];
  }
  else {
    if (pPVar10 == pPVar11) {
      uVar17 = (longlong)pPVar10 - (longlong)pPVar12 >> 3;
      if (0x1ffffffffffffffe < uVar17) {
        std::_Xlength_error("vector<T> too long");
        pcVar1 = (code *)swi(3);
        (*pcVar1)();
        return;
      }
      uVar17 = uVar17 + 1;
      uVar7 = (longlong)pPVar11 - (longlong)pPVar12 >> 3;
      if (uVar7 < uVar17) {
        if (0x1fffffffffffffff - (uVar7 >> 1) < uVar7) {
          uVar7 = 0;
        }
        else {
          uVar7 = uVar7 + (uVar7 >> 1);
        }
        if (uVar7 < uVar17) {
          uVar7 = uVar17;
        }
        FUN_18005cff0(&local_b8,uVar7);
        pPVar10 = local_b0;
        pPVar13 = local_b8;
      }
    }
    PVar6 = local_c8;
    if (pPVar10 == (POINT *)0x0) goto LAB_18005c9ad;
  }
  *pPVar10 = PVar6;
LAB_18005c9ad:
  local_b0 = pPVar10 + 1;
  iVar9 = (int)((longlong)local_b0 - (longlong)pPVar13 >> 3);
  if (this[0xfc] == (CChartSurfaceSerie)0x0) {
    pPVar13->y = pPVar13[1].y;
    pPVar13[iVar9 - 1U].y = pPVar13[iVar9 - 2U].y;
    if (this[0x70] == (CChartSurfaceSerie)0x0) {
      lVar4 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x10),*(double *)(this + 0x68),-1);
    }
    else {
      iVar3 = CChartAxis::GetPosition(*(CChartAxis **)(this + 0x18));
      lVar4 = (int)((double)(*(int *)(this + 0x60) - *(int *)(this + 0x58)) *
                   ((double)iVar3 / DAT_18027deb0)) + *(int *)(this + 0x58);
    }
    pPVar13->x = lVar4;
    pPVar13[iVar9 - 1U].x = lVar4;
  }
  else {
    pPVar13->x = pPVar13[1].x;
    pPVar13[iVar9 - 1U].x = pPVar13[iVar9 - 2U].x;
    if (this[0x70] == (CChartSurfaceSerie)0x0) {
      lVar4 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x10),*(double *)(this + 0x68),-1);
    }
    else {
      iVar3 = CChartAxis::GetPosition(*(CChartAxis **)(this + 0x18));
      lVar4 = (int)((double)(*(int *)(this + 100) - *(int *)(this + 0x5c)) *
                   ((double)iVar3 / DAT_18027deb0)) + *(int *)(this + 0x5c);
    }
    pPVar13->y = lVar4;
    pPVar13[iVar9 - 1U].y = lVar4;
  }
  CDC::SetBkMode(param_1,1);
  local_58.left = *(LONG *)(this + 0x58);
  local_58.top = *(LONG *)(this + 0x5c);
  local_58.right = *(LONG *)(this + 0x60);
  local_58.bottom = *(LONG *)(this + 100);
  InflateRect(&local_58,-1,-1);
  CDC::SetBkMode(param_1,1);
  CDC::IntersectClipRect(param_1,&local_58);
  Polygon(*(HDC *)(param_1 + 8),pPVar13,iVar9);
  CDC::SelectClipRgn(param_1,(CRgn *)0x0);
  CDC::SelectObject(param_1,local_88);
  DeleteObject(local_90);
  local_98 = CBrush::vftable;
  CImageList::~CImageList((CImageList *)&local_98);
  operator_delete(pPVar13);
  return;
}

