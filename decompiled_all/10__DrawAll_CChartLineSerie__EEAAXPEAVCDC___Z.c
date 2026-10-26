
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* private: virtual void __cdecl CChartLineSerie::DrawAll(class CDC * __ptr64) __ptr64 */

void __thiscall CChartLineSerie::DrawAll(CChartLineSerie *this,CDC *param_1)

{
  longlong lVar1;
  undefined1 auVar2 [16];
  undefined1 auVar3 [16];
  POINT PVar4;
  LONG LVar5;
  char cVar6;
  bool bVar7;
  int iVar8;
  int iVar9;
  HPEN pHVar10;
  __uint64 _Var11;
  POINT *pPVar12;
  longlong lVar13;
  ulonglong uVar14;
  POINT *pPVar15;
  LONG *pLVar16;
  POINT *pPVar17;
  ulonglong uVar18;
  POINT *pPVar19;
  uint uVar20;
  ulonglong uVar21;
  POINT *pPVar22;
  uint uVar23;
  undefined1 auStackY_118 [32];
  uint local_e8;
  uint local_e4;
  POINT local_e0;
  POINT *local_d8;
  POINT local_d0;
  uint local_c8;
  POINT *local_c0;
  SChartXYPoint *local_b8;
  undefined **local_b0;
  undefined8 local_a8;
  undefined **local_a0;
  undefined8 local_98;
  longlong local_90;
  POINT *local_88;
  CDC *local_80;
  double local_78;
  double local_70;
  undefined8 local_60;
  undefined8 local_58;
  ulonglong local_48;
  
                    /* 0x4f030  1275  ?DrawAll@CChartLineSerie@@EEAAXPEAVCDC@@@Z */
  local_60 = 0xfffffffffffffffe;
  local_48 = DAT_180373300 ^ (ulonglong)auStackY_118;
  if (this[0x48] == (CChartLineSerie)0x0) {
    return;
  }
  if (param_1 == (CDC *)0x0) {
    return;
  }
  if (*(longlong *)(param_1 + 8) == 0) {
    return;
  }
  pPVar15 = (POINT *)0x0;
  iVar9 = 0;
  local_e8 = 0;
  local_e4 = 0;
  local_80 = param_1;
  cVar6 = (**(code **)(*(longlong *)this + 0x68))(this,&local_e8,&local_e4);
  if (cVar6 == '\0') {
    return;
  }
  if (local_e8 != 0) {
    local_e8 = local_e8 - 1;
  }
  iVar8 = (**(code **)(*(longlong *)this + 0x20))(this);
  if (local_e4 < iVar8 - 1U) {
    local_e4 = local_e4 + 1;
  }
  if (local_e4 == local_e8) {
    return;
  }
  local_a8 = 0;
  local_b0 = CPen::vftable;
  local_98 = 0;
  local_a0 = CPen::vftable;
  if (*(uint *)(this + 0xfc) == 0) {
    pHVar10 = CreatePen(0,*(DWORD *)(this + 0xf8),*(COLORREF *)(this + 0x4c));
    CGdiObject::Attach((CGdiObject *)&local_b0,pHVar10);
    pHVar10 = CreatePen(*(int *)(this + 0xfc),*(int *)(this + 0xf8),*(COLORREF *)(this + 0x50));
  }
  else {
    local_58 = (CPen *)((ulonglong)*(uint *)(this + 0x4c) << 0x20);
    pHVar10 = ExtCreatePen(*(uint *)(this + 0xfc) | 0x10000,*(DWORD *)(this + 0xf8),
                           (LOGBRUSH *)&local_58,0,(DWORD *)0x0);
    CGdiObject::Attach((CGdiObject *)&local_b0,pHVar10);
    local_58._4_4_ = *(COLORREF *)(this + 0x50);
    pHVar10 = ExtCreatePen(*(uint *)(this + 0xfc) | 0x10000,*(DWORD *)(this + 0xf8),
                           (LOGBRUSH *)&local_58,0,(DWORD *)0x0);
  }
  CGdiObject::Attach((CGdiObject *)&local_a0,pHVar10);
  CDC::SetBkMode(param_1,1);
  CDC::IntersectClipRect(param_1,(tagRECT *)(this + 0x58));
  local_58 = CDC::SelectObject(param_1,(CPen *)&local_b0);
  if (this[0x100] == (CChartLineSerie)0x0) {
    iVar8 = local_e4 - local_e8;
    if (iVar8 == 0) goto LAB_18004f69c;
    auVar2 = ZEXT816(8) * ZEXT416(iVar8 + 1);
    _Var11 = auVar2._0_8_;
    if (auVar2._8_8_ != 0) {
      _Var11 = 0xffffffffffffffff;
    }
    local_d8 = operator_new__(_Var11);
    pPVar12 = local_d8;
    if (local_d8 == (POINT *)0x0) {
      local_d8 = (POINT *)0x0;
    }
    else {
      for (; -1 < iVar8; iVar8 = iVar8 + -1) {
        pPVar12->x = 0;
        pPVar12->y = 0;
        pPVar12 = pPVar12 + 1;
      }
    }
    pPVar12 = pPVar15;
    if (this[0x49] != (CChartLineSerie)0x0) {
      iVar8 = local_e4 - local_e8;
      auVar2 = ZEXT816(8) * ZEXT416(iVar8 + 1);
      _Var11 = auVar2._0_8_;
      if (auVar2._8_8_ != 0) {
        _Var11 = 0xffffffffffffffff;
      }
      pPVar12 = operator_new__(_Var11);
      pPVar17 = pPVar12;
      if (pPVar12 == (POINT *)0x0) {
        pPVar12 = (POINT *)0x0;
      }
      else {
        for (; -1 < iVar8; iVar8 = iVar8 + -1) {
          pPVar17->x = 0;
          pPVar17->y = 0;
          pPVar17 = pPVar17 + 1;
        }
      }
    }
    *(uint *)(this + 0xc0) = local_e8;
    if (local_e8 <= local_e4) {
      lVar13 = (longlong)local_d8 - (longlong)pPVar12;
      pPVar17 = pPVar12;
      pPVar19 = pPVar15;
      pPVar22 = pPVar15;
      do {
        uVar14 = (ulonglong)*(uint *)(this + 0xc0);
        lVar1 = *(longlong *)(this + 0xa0);
        local_78 = *(double *)(lVar1 + uVar14 * 0x18);
        local_70 = *(double *)(lVar1 + 8 + uVar14 * 0x18);
        if (local_70 != DAT_180372788) {
          local_e0.x = 0;
          local_e0.y = 0;
          bVar7 = CChartSerie::ValueToScreen
                            ((CChartSerie *)this,local_78,local_70,(CPoint *)&local_e0,
                             *(void **)(lVar1 + 0x10 + uVar14 * 0x18),*(int *)(this + 0x74));
          PVar4 = local_e0;
          if (bVar7) {
            LVar5 = local_e0.y;
            if (((int)pPVar19 != local_e0.x) || ((uint)pPVar22 != local_e0.y)) {
              *(POINT *)(lVar13 + (longlong)pPVar17) = local_e0;
              local_d0 = local_e0;
              if (this[0x49] != (CChartLineSerie)0x0) {
                local_e0.y = local_e0.y + *(int *)(this + 0x54);
                local_e0.x = local_e0.x + *(int *)(this + 0x54);
                *pPVar17 = local_e0;
              }
              pPVar15 = (POINT *)(ulonglong)((int)pPVar15 + 1);
              pPVar17 = pPVar17 + 1;
              pPVar22 = (POINT *)(ulonglong)(uint)LVar5;
              pPVar19 = (POINT *)((ulonglong)PVar4 & 0xffffffff);
            }
          }
        }
        iVar9 = (int)pPVar15;
        *(int *)(this + 0xc0) = *(int *)(this + 0xc0) + 1;
        param_1 = local_80;
      } while (*(uint *)(this + 0xc0) <= local_e4);
    }
    *(int *)(this + 0xc0) = *(int *)(this + 0xc0) + -1;
    if (this[0x49] != (CChartLineSerie)0x0) {
      CDC::SelectObject(param_1,(CPen *)&local_a0);
      Polyline(*(HDC *)(param_1 + 8),pPVar12,iVar9);
    }
    CDC::SelectObject(param_1,(CPen *)&local_b0);
    pPVar15 = local_d8;
    Polyline(*(HDC *)(param_1 + 8),local_d8,iVar9);
    operator_delete__(pPVar15);
  }
  else {
    local_e8 = 0;
    iVar9 = (**(code **)(*(longlong *)this + 0x20))(this);
    local_e4 = iVar9 - 1;
    local_b8 = (SChartXYPoint *)0x0;
    local_d0.x = 0;
    local_d0.y = 0;
    local_d8 = (POINT *)0x0;
    CChartXYSerie::GetBezierControlPoints
              ((CChartXYSerie *)this,local_e8,local_e4,&local_b8,(SChartXYPoint **)&local_d0,
               (SChartXYPoint **)&local_d8);
    uVar20 = (local_e4 - local_e8) - 1;
    iVar9 = uVar20 * 3;
    uVar23 = iVar9 + 1;
    local_e0.x = uVar23;
    auVar2._8_8_ = 0;
    auVar2._0_8_ = CONCAT44(0,uVar23);
    _Var11 = SUB168(ZEXT816(8) * auVar2,0);
    if (SUB168(ZEXT816(8) * auVar2,8) != 0) {
      _Var11 = 0xffffffffffffffff;
    }
    local_c8 = uVar20;
    local_c0 = operator_new__(_Var11);
    pPVar15 = local_c0;
    iVar8 = iVar9;
    if (local_c0 == (POINT *)0x0) {
      local_c0 = (POINT *)0x0;
    }
    else {
      for (; -1 < iVar8; iVar8 = iVar8 + -1) {
        pPVar15->x = 0;
        pPVar15->y = 0;
        pPVar15 = pPVar15 + 1;
      }
    }
    local_88 = (POINT *)0x0;
    if (this[0x49] != (CChartLineSerie)0x0) {
      auVar3._8_8_ = 0;
      auVar3._0_8_ = CONCAT44(0,uVar23);
      _Var11 = SUB168(ZEXT816(8) * auVar3,0);
      if (SUB168(ZEXT816(8) * auVar3,8) != 0) {
        _Var11 = 0xffffffffffffffff;
      }
      local_88 = operator_new__(_Var11);
      pPVar15 = local_88;
      if (local_88 == (POINT *)0x0) {
        local_88 = (POINT *)0x0;
      }
      else {
        for (; -1 < iVar9; iVar9 = iVar9 + -1) {
          pPVar15->x = 0;
          pPVar15->y = 0;
          pPVar15 = pPVar15 + 1;
        }
      }
    }
    pPVar15 = local_c0;
    uVar14 = 0;
    if (uVar20 != 0) {
      uVar23 = 2;
      pLVar16 = &local_88[2].y;
      local_90 = (longlong)local_c0 - (longlong)local_88;
      uVar18 = (ulonglong)local_c8;
      uVar21 = uVar14;
      do {
        CChartSerie::ValueToScreen
                  ((CChartSerie *)this,*(double *)(local_b8 + uVar21),
                   *(double *)(local_b8 + uVar21 + 8),(CPoint *)(pPVar15 + uVar14),(void *)0x0,-1);
        CChartSerie::ValueToScreen
                  ((CChartSerie *)this,*(double *)(uVar21 + (longlong)local_d0),
                   *(double *)(uVar21 + 8 + (longlong)local_d0),(CPoint *)(pPVar15 + (uVar23 - 1)),
                   (void *)0x0,-1);
        CChartSerie::ValueToScreen
                  ((CChartSerie *)this,*(double *)((longlong)&local_d8->x + uVar21),
                   *(double *)((longlong)&local_d8[1].x + uVar21),(CPoint *)(pPVar15 + uVar23),
                   (void *)0x0,-1);
        if (this[0x49] != (CChartLineSerie)0x0) {
          *(undefined8 *)(pLVar16 + -5) = *(undefined8 *)(local_90 + -0x14 + (longlong)pLVar16);
          iVar9 = *(int *)(this + 0x54);
          pLVar16[-5] = pLVar16[-5] + iVar9;
          pLVar16[-4] = pLVar16[-4] + iVar9;
          *(undefined8 *)(pLVar16 + -3) = *(undefined8 *)(local_90 + -0xc + (longlong)pLVar16);
          iVar9 = *(int *)(this + 0x54);
          pLVar16[-3] = pLVar16[-3] + iVar9;
          pLVar16[-2] = pLVar16[-2] + iVar9;
          *(POINT *)(pLVar16 + -1) = *(POINT *)(local_90 + -4 + (longlong)pLVar16);
          iVar9 = *(int *)(this + 0x54);
          ((POINT *)(pLVar16 + -1))->x = ((POINT *)(pLVar16 + -1))->x + iVar9;
          *pLVar16 = *pLVar16 + iVar9;
        }
        uVar14 = (ulonglong)((int)uVar14 + 3);
        uVar23 = uVar23 + 3;
        pLVar16 = pLVar16 + 6;
        uVar21 = uVar21 + 0x18;
        uVar18 = uVar18 - 1;
      } while (uVar18 != 0);
      param_1 = local_80;
      uVar23 = local_e0.x;
    }
    pPVar17 = local_88;
    pPVar12 = local_c0;
    pPVar15 = local_c0 + uVar14;
    CChartSerie::ValueToScreen
              ((CChartSerie *)this,*(double *)(local_b8 + (ulonglong)local_c8 * 0x18),
               *(double *)(local_b8 + (ulonglong)local_c8 * 0x18 + 8),(CPoint *)pPVar15,(void *)0x0,
               -1);
    if (this[0x49] != (CChartLineSerie)0x0) {
      pPVar17[uVar14] = *pPVar15;
      iVar9 = *(int *)(this + 0x54);
      pPVar17[uVar14].x = pPVar17[uVar14].x + iVar9;
      pPVar17[uVar14].y = pPVar17[uVar14].y + iVar9;
      CDC::SelectObject(param_1,(CPen *)&local_a0);
      PolyBezier(*(HDC *)(param_1 + 8),pPVar17,uVar23);
      CDC::SelectObject(param_1,(CPen *)&local_b0);
      operator_delete__(pPVar17);
    }
    PolyBezier(*(HDC *)(param_1 + 8),pPVar12,uVar23);
    operator_delete__(local_b8);
    operator_delete__((void *)local_d0);
    operator_delete__(local_d8);
  }
  operator_delete__(pPVar12);
LAB_18004f69c:
  CDC::SelectClipRgn(param_1,(CRgn *)0x0);
  CDC::SelectObject(param_1,local_58);
  CGdiObject::DeleteObject((CGdiObject *)&local_b0);
  CGdiObject::DeleteObject((CGdiObject *)&local_a0);
  local_a0 = CPen::vftable;
  CImageList::~CImageList((CImageList *)&local_a0);
  local_b0 = CPen::vftable;
  CImageList::~CImageList((CImageList *)&local_b0);
  return;
}

