
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_140645900(longlong param_1,CDC *param_2)

{
  float *pfVar1;
  float fVar2;
  ulong *puVar3;
  short sVar4;
  HRGN pHVar5;
  CImageList *this;
  int iVar6;
  longlong lVar7;
  int iVar8;
  double *pdVar9;
  longlong lVar10;
  longlong lVar11;
  int iVar12;
  int iVar13;
  int iVar14;
  longlong *plVar15;
  float fVar16;
  double dVar17;
  undefined1 auStackY_138 [32];
  POINT *local_e0;
  longlong local_d8;
  undefined8 local_d0;
  longlong local_c0;
  int local_b8;
  ulong *local_b0;
  longlong local_a8;
  undefined **local_a0;
  HBRUSH local_98;
  undefined **local_90;
  HBRUSH local_88;
  CDC *local_80;
  undefined8 local_78;
  undefined1 local_70 [8];
  undefined8 local_68;
  ulonglong local_60;
  
  local_78 = 0xfffffffffffffffe;
  local_60 = DAT_140c095f0 ^ (ulonglong)auStackY_138;
  if (*(int *)(param_1 + 0x6f8) == 0) {
    return;
  }
  if (*(int *)(param_1 + 0x6fc) < 1) {
    return;
  }
  if (*(int *)(param_1 + 0x2b0) <= *(int *)(param_1 + 0x6fc)) {
    return;
  }
  iVar12 = (*(int *)(param_1 + 0x10) - *(int *)(param_1 + 8)) + -2;
  local_70._4_4_ = *(undefined4 *)(param_1 + 0x29c);
  local_70._0_4_ = 1;
  local_68 = (HRGN)CONCAT44(*(undefined4 *)(param_1 + 0x298),iVar12);
  local_80 = param_2;
  CDC::FillSolidRect(param_2,(tagRECT *)local_70,DAT_140dad270);
  fVar2 = DAT_140987428;
  if (*(double *)(param_1 + 0x290) <= DAT_1409a9478 && DAT_1409a9478 != *(double *)(param_1 + 0x290)
     ) {
    return;
  }
  pfVar1 = (float *)(*(longlong *)(param_1 + 0x2a0) + (longlong)*(int *)(param_1 + 0x6fc) * 4);
  if (*pfVar1 <= DAT_140987428 && DAT_140987428 != *pfVar1) {
    return;
  }
  if (*(short *)(param_1 + 0x710) == 0) {
    FUN_140642e90(param_1,param_2);
    goto LAB_14064611e;
  }
  lVar7 = 0;
  local_e0 = (POINT *)0x0;
  local_d8 = 0;
  local_d0 = 0;
  FUN_1406457b0(&local_e0,400);
  local_b8 = (*(int *)(param_1 + 0x298) - *(int *)(param_1 + 0x29c)) / *(int *)(param_1 + 0x6c4) + 2
  ;
  lVar10 = (longlong)local_b8;
  local_a8 = lVar10;
  if (0 < local_b8) {
    do {
      if (fVar2 <= (float)*(double *)(*(longlong *)(param_1 + 0x4b0) + lVar7 * 8)) {
        FUN_1403375f0(&DAT_1410f4580,param_2,0);
      }
      lVar7 = lVar7 + 1;
    } while (lVar7 < lVar10);
  }
  if (*(short *)(param_1 + 0x710) == 1) {
    CBrush::CBrush((CBrush *)&local_90,0xffffff);
    local_b0 = &DAT_140bfe780;
    plVar15 = (longlong *)(param_1 + 0x638);
    local_c0 = 6;
    do {
      if ((*(int *)*plVar15 != 0) && (*(int *)*plVar15 < *(int *)(param_1 + 0x6fc))) {
        iVar14 = 0;
        lVar10 = 0;
        iVar13 = 0;
        lVar11 = 0;
        lVar7 = local_a8;
        iVar6 = *(int *)(param_1 + 0x298) + 1;
        if (0 < local_a8) {
          do {
            iVar8 = (int)((double)*(int *)(param_1 + 0x298) -
                         (((double)iVar13 * *(double *)(param_1 + 0x720) +
                          *(double *)(param_1 + 0x6b8)) - *(double *)(param_1 + 0x6b8)) *
                         *(double *)(param_1 + 0x718));
            fVar16 = (float)*(double *)(*(longlong *)(*plVar15 + 0xc) + lVar11 * 8);
            if ((fVar2 <= fVar16) &&
               (sVar4 = (short)(int)((double)((float)iVar12 * fVar16) / *(double *)(param_1 + 0x290)
                                    ), 0 < sVar4)) {
              if (lVar10 == 0) {
                local_e0->x = 0;
                local_e0->y = iVar6;
                lVar10 = 1;
                iVar14 = 1;
              }
              else {
                local_e0[lVar10].x = (int)sVar4;
                local_e0[lVar10].y = iVar8;
                iVar14 = iVar14 + 1;
                lVar10 = lVar10 + 1;
                if (0x185 < lVar10) {
                  FUN_1406457b0(&local_e0,(local_d8 - (longlong)local_e0 >> 3) + 400);
                  lVar7 = local_a8;
                }
              }
            }
            iVar13 = iVar13 + 1;
            lVar11 = lVar11 + 1;
            iVar6 = iVar8;
          } while (lVar11 < lVar7);
        }
        puVar3 = local_b0;
        iVar6 = local_b8 + -1;
        if (-1 < iVar6) {
          pdVar9 = (double *)(*(longlong *)(*plVar15 + 0xc) + -8 + lVar7 * 8);
          iVar13 = *(int *)(param_1 + 0x29c);
          do {
            dVar17 = (double)iVar6;
            if ((fVar2 <= (float)*pdVar9) &&
               (0 < (short)(int)((double)((float)iVar12 * (float)*pdVar9) /
                                *(double *)(param_1 + 0x290)))) {
              local_e0[lVar10].x = 0;
              local_e0[lVar10].y = iVar13;
              iVar14 = iVar14 + 1;
              break;
            }
            pdVar9 = pdVar9 + -1;
            iVar6 = iVar6 + -1;
            iVar13 = (int)((double)*(int *)(param_1 + 0x298) -
                          ((dVar17 * *(double *)(param_1 + 0x720) + *(double *)(param_1 + 0x6b8)) -
                          *(double *)(param_1 + 0x6b8)) * *(double *)(param_1 + 0x718));
          } while (-1 < iVar6);
        }
        CBrush::CBrush((CBrush *)&local_a0,*local_b0);
        local_68 = (HRGN)0x0;
        local_70 = (undefined1  [8])CRgn::vftable;
        pHVar5 = CreatePolygonRgn(local_e0,iVar14,2);
        CGdiObject::Attach((CGdiObject *)local_70,pHVar5);
        param_2 = local_80;
        FillRgn(*(HDC *)(local_80 + 8),local_68,local_98);
        FrameRgn(*(HDC *)(param_2 + 8),local_68,local_88,1,1);
        local_70 = (undefined1  [8])CRgn::vftable;
        CImageList::~CImageList((CImageList *)local_70);
        local_a0 = CBrush::vftable;
        CImageList::~CImageList((CImageList *)&local_a0);
        local_b0 = puVar3;
      }
      plVar15 = plVar15 + 1;
      local_b0 = local_b0 + 1;
      local_c0 = local_c0 + -1;
    } while (local_c0 != 0);
    local_90 = CBrush::vftable;
    this = (CImageList *)&local_90;
LAB_1406460ee:
    local_c0 = 0;
    CImageList::~CImageList(this);
  }
  else if (*(short *)(param_1 + 0x710) == 2) {
    CBrush::CBrush((CBrush *)&local_a0,0xffffff);
    local_b0 = &DAT_140bfe798;
    plVar15 = (longlong *)(param_1 + 0x608);
    local_c0 = 6;
    do {
      if ((*(int *)*plVar15 != 0) && (*(int *)*plVar15 < *(int *)(param_1 + 0x6fc))) {
        iVar14 = 0;
        lVar10 = 0;
        iVar13 = 0;
        lVar11 = 0;
        lVar7 = local_a8;
        iVar6 = *(int *)(param_1 + 0x298) + 1;
        if (0 < local_a8) {
          do {
            iVar8 = (int)((double)*(int *)(param_1 + 0x298) -
                         (((double)iVar13 * *(double *)(param_1 + 0x720) +
                          *(double *)(param_1 + 0x6b8)) - *(double *)(param_1 + 0x6b8)) *
                         *(double *)(param_1 + 0x718));
            fVar16 = (float)*(double *)(*(longlong *)(*plVar15 + 0xc) + lVar11 * 8);
            if ((fVar2 <= fVar16) &&
               (sVar4 = (short)(int)((double)((float)iVar12 * fVar16) / *(double *)(param_1 + 0x290)
                                    ), 0 < sVar4)) {
              if (lVar10 == 0) {
                local_e0->x = 0;
                local_e0->y = iVar6;
                lVar10 = 1;
                iVar14 = 1;
              }
              else {
                local_e0[lVar10].x = (int)sVar4;
                local_e0[lVar10].y = iVar8;
                iVar14 = iVar14 + 1;
                lVar10 = lVar10 + 1;
                if (0x185 < lVar10) {
                  FUN_1406457b0(&local_e0,(local_d8 - (longlong)local_e0 >> 3) + 400);
                  lVar7 = local_a8;
                }
              }
            }
            iVar13 = iVar13 + 1;
            lVar11 = lVar11 + 1;
            iVar6 = iVar8;
          } while (lVar11 < lVar7);
        }
        puVar3 = local_b0;
        iVar6 = local_b8 + -1;
        if (-1 < iVar6) {
          pdVar9 = (double *)(*(longlong *)(*plVar15 + 0xc) + -8 + lVar7 * 8);
          iVar13 = *(int *)(param_1 + 0x29c);
          do {
            dVar17 = (double)iVar6;
            if ((fVar2 <= (float)*pdVar9) &&
               (0 < (short)(int)((double)((float)iVar12 * (float)*pdVar9) /
                                *(double *)(param_1 + 0x290)))) {
              local_e0[lVar10].x = 0;
              local_e0[lVar10].y = iVar13;
              iVar14 = iVar14 + 1;
              break;
            }
            pdVar9 = pdVar9 + -1;
            iVar6 = iVar6 + -1;
            iVar13 = (int)((double)*(int *)(param_1 + 0x298) -
                          ((dVar17 * *(double *)(param_1 + 0x720) + *(double *)(param_1 + 0x6b8)) -
                          *(double *)(param_1 + 0x6b8)) * *(double *)(param_1 + 0x718));
          } while (-1 < iVar6);
        }
        CBrush::CBrush((CBrush *)&local_90,*local_b0);
        local_68 = (HRGN)0x0;
        local_70 = (undefined1  [8])CRgn::vftable;
        pHVar5 = CreatePolygonRgn(local_e0,iVar14,2);
        CGdiObject::Attach((CGdiObject *)local_70,pHVar5);
        param_2 = local_80;
        FillRgn(*(HDC *)(local_80 + 8),local_68,local_88);
        FrameRgn(*(HDC *)(param_2 + 8),local_68,local_98,1,1);
        local_70 = (undefined1  [8])CRgn::vftable;
        CImageList::~CImageList((CImageList *)local_70);
        local_90 = CBrush::vftable;
        CImageList::~CImageList((CImageList *)&local_90);
        local_b0 = puVar3;
      }
      plVar15 = plVar15 + 1;
      local_b0 = local_b0 + 1;
      local_c0 = local_c0 + -1;
    } while (local_c0 != 0);
    local_a0 = CBrush::vftable;
    this = (CImageList *)&local_a0;
    goto LAB_1406460ee;
  }
  if (local_e0 != (POINT *)0x0) {
    std::_Container_base0::_Orphan_all((_Container_base0 *)&local_e0);
    operator_delete(local_e0);
  }
LAB_14064611e:
  FUN_140644570(param_1,param_2);
  return;
}

