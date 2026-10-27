
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_180025de0(int *param_1,longlong param_2,longlong param_3,longlong param_4)

{
  int iVar1;
  int iVar2;
  ushort uVar3;
  undefined1 auVar4 [16];
  undefined1 auVar5 [16];
  undefined1 auVar6 [16];
  float fVar7;
  double dVar8;
  float fVar9;
  float fVar10;
  double dVar11;
  short sVar12;
  uint uVar13;
  int iVar14;
  int iVar15;
  __uint64 _Var16;
  void *pvVar17;
  void *_Dst;
  void *_Dst_00;
  longlong lVar18;
  double *pdVar19;
  double *pdVar20;
  float *pfVar21;
  ulonglong uVar22;
  ulonglong uVar23;
  longlong lVar24;
  int iVar25;
  int iVar26;
  int iVar27;
  longlong lVar28;
  int iVar29;
  int iVar30;
  float *pfVar31;
  longlong lVar32;
  int iVar33;
  longlong lVar34;
  longlong lVar35;
  int iVar36;
  double extraout_XMM0_Qa;
  double dVar37;
  double dVar38;
  double dVar39;
  double dVar40;
  double dVar41;
  int local_118;
  int local_108;
  float *local_100;
  
  iVar15 = *param_1;
  iVar33 = 1;
  lVar18 = 1;
  dVar40 = (double)*(float *)(*(longlong *)(param_1 + 0x3e83) + 0xf);
  dVar38 = (double)*(float *)(*(longlong *)(param_1 + 0x3e83) + 0xb);
  if (1 < iVar15) {
    if (3 < iVar15 + -1) {
      pfVar21 = (float *)(*(longlong *)(param_1 + 0x3e83) + 0x2e);
      uVar13 = (iVar15 - 5U >> 2) + 1;
      uVar23 = (ulonglong)uVar13;
      iVar33 = uVar13 * 4 + 1;
      lVar18 = (ulonglong)uVar13 * 4 + 1;
      do {
        if ((double)pfVar21[1] <= dVar40) {
          dVar40 = (double)pfVar21[1];
        }
        if (dVar38 <= (double)*pfVar21) {
          dVar38 = (double)*pfVar21;
        }
        if ((double)*(float *)((longlong)pfVar21 + 0x27) <= dVar40) {
          dVar40 = (double)*(float *)((longlong)pfVar21 + 0x27);
        }
        if (dVar38 <= (double)*(float *)((longlong)pfVar21 + 0x23)) {
          dVar38 = (double)*(float *)((longlong)pfVar21 + 0x23);
        }
        if ((double)*(float *)((longlong)pfVar21 + 0x4a) <= dVar40) {
          dVar40 = (double)*(float *)((longlong)pfVar21 + 0x4a);
        }
        if (dVar38 <= (double)*(float *)((longlong)pfVar21 + 0x46)) {
          dVar38 = (double)*(float *)((longlong)pfVar21 + 0x46);
        }
        if ((double)*(float *)((longlong)pfVar21 + 0x6d) <= dVar40) {
          dVar40 = (double)*(float *)((longlong)pfVar21 + 0x6d);
        }
        if (dVar38 <= (double)*(float *)((longlong)pfVar21 + 0x69)) {
          dVar38 = (double)*(float *)((longlong)pfVar21 + 0x69);
        }
        pfVar21 = pfVar21 + 0x23;
        uVar23 = uVar23 - 1;
      } while (uVar23 != 0);
    }
    if (iVar33 < iVar15) {
      pfVar21 = (float *)(lVar18 * 0x23 + 0xb + *(longlong *)(param_1 + 0x3e83));
      uVar23 = (ulonglong)(uint)(iVar15 - iVar33);
      do {
        if ((double)pfVar21[1] <= dVar40) {
          dVar40 = (double)pfVar21[1];
        }
        if (dVar38 <= (double)*pfVar21) {
          dVar38 = (double)*pfVar21;
        }
        pfVar21 = (float *)((longlong)pfVar21 + 0x23);
        uVar23 = uVar23 - 1;
      } while (uVar23 != 0);
    }
  }
  if ((dVar40 <= DAT_1800eb7c0) && (dVar38 <= DAT_1800eb7c0)) {
    if (dVar40 < DAT_1800eb9c8) {
      dVar40 = DAT_1800eb9c8;
    }
    if (dVar38 < DAT_1800eb9c8) {
      dVar38 = DAT_1800eb9c8;
    }
    uVar3 = *(ushort *)((longlong)param_1 + 0xfda7);
    uVar23 = (ulonglong)uVar3;
    iVar33 = 100;
    local_108 = 100;
    if (((((uVar3 == 0) || (uVar3 == 1)) || (uVar3 == 2)) &&
        (iVar33 = 100, iVar14 = FUN_180010070(param_1), iVar14 == 0)) &&
       ((_DAT_1800eba20 < dVar38 + extraout_XMM0_Qa ||
        ((_DAT_1800eba18 < dVar38 + extraout_XMM0_Qa && (_DAT_1800eba10 < dVar38 - dVar40)))))) {
      iVar33 = 10;
      local_108 = 10;
    }
    dVar11 = DAT_1800eba08;
    dVar8 = DAT_1800eb760;
    iVar14 = (int)(((double)iVar33 * dVar38 - DAT_1800eb760) + DAT_1800eba08);
    iVar36 = (int)((double)iVar33 * dVar40 + DAT_1800eb760 + DAT_1800eba08);
    iVar33 = iVar14 - iVar36;
    iVar29 = iVar33 + 1;
    if (0 < iVar29) {
      local_118 = 0;
      if ((50000000 < iVar15 * iVar29) &&
         (local_118 = iVar15 - (int)(50000000 / (longlong)iVar29), local_118 < 0)) {
        local_118 = 0;
      }
      iVar15 = FUN_1800a3230(param_1 + 0x3f64,uVar23 & 0xffff);
      if (iVar15 == 0) {
        sVar12 = FUN_180012920(param_1,*(undefined2 *)((longlong)param_1 + 0xfda7),param_1 + 0x3f64)
        ;
        auVar4._8_8_ = 0;
        auVar4._0_8_ = (longlong)*param_1;
        _Var16 = SUB168(ZEXT816(8) * auVar4,0);
        if (SUB168(ZEXT816(8) * auVar4,8) != 0) {
          _Var16 = 0xffffffffffffffff;
        }
        pvVar17 = operator_new__(_Var16);
        iVar15 = FUN_180012790(param_1,pvVar17);
        if (iVar15 != 0) {
          uVar23 = (ulonglong)iVar29;
          auVar5._8_8_ = 0;
          auVar5._0_8_ = uVar23;
          _Var16 = SUB168(ZEXT816(8) * auVar5,0);
          if (SUB168(ZEXT816(8) * auVar5,8) != 0) {
            _Var16 = 0xffffffffffffffff;
          }
          _Dst = operator_new__(_Var16);
          memset(_Dst,0,uVar23 * 8);
          auVar6._8_8_ = 0;
          auVar6._0_8_ = uVar23;
          _Var16 = SUB168(ZEXT816(8) * auVar6,0);
          if (SUB168(ZEXT816(8) * auVar6,8) != 0) {
            _Var16 = 0xffffffffffffffff;
          }
          _Dst_00 = operator_new__(_Var16);
          dVar38 = DAT_1800eba00;
          fVar10 = DAT_1800eb804;
          dVar40 = DAT_1800eb780;
          fVar9 = DAT_1800eb768;
          fVar7 = DAT_1800eb6c8;
          lVar18 = (longlong)local_118;
          iVar15 = (int)*(float *)(param_3 + -4 + (longlong)*param_1 * 4);
          if (local_118 < *param_1 - iVar15) {
            pfVar21 = (float *)(param_2 + (lVar18 + iVar15) * 4);
            lVar28 = lVar18 * 0x23;
            local_100 = (float *)((longlong)pvVar17 + lVar18 * 8 + 4);
            do {
              if (fVar7 <= *local_100) {
                dVar37 = (double)*local_100;
                dVar41 = (double)*(float *)(*(longlong *)(param_1 + 0x3e83) + 0x1b + lVar28);
                if ((sVar12 == 1) || (sVar12 == 0xc)) {
                  dVar37 = dVar37 / dVar40;
                }
                lVar18 = 0;
                if (3 < (longlong)uVar23) {
                  dVar39 = dVar8 - dVar41 / dVar37;
                  lVar24 = (uVar23 - 4 >> 2) + 1;
                  lVar18 = lVar24 * 4;
                  pdVar20 = (double *)((longlong)_Dst + 0x10);
                  do {
                    lVar24 = lVar24 + -1;
                    pdVar20[-2] = dVar39 * pdVar20[-2];
                    pdVar20[-1] = dVar39 * pdVar20[-1];
                    *pdVar20 = dVar39 * *pdVar20;
                    pdVar20[1] = dVar39 * pdVar20[1];
                    pdVar20 = pdVar20 + 4;
                  } while (lVar24 != 0);
                }
                if (lVar18 < (longlong)uVar23) {
                  do {
                    lVar18 = lVar18 + 1;
                    *(double *)((longlong)_Dst + lVar18 * 8 + -8) =
                         (dVar8 - dVar41 / dVar37) * *(double *)((longlong)_Dst + lVar18 * 8 + -8);
                  } while (lVar18 < (longlong)uVar23);
                }
                iVar25 = (int)((float)local_108 *
                               *(float *)(*(longlong *)(param_1 + 0x3e83) + 0xf + lVar28) + fVar9);
                iVar29 = iVar25;
                if (iVar25 < iVar36) {
                  iVar29 = iVar36;
                }
                iVar26 = iVar14;
                if ((iVar29 <= iVar14) && (iVar26 = iVar25, iVar25 < iVar36)) {
                  iVar26 = iVar36;
                }
                iVar26 = iVar26 - iVar36;
                iVar25 = (int)((float)local_108 *
                               *(float *)(*(longlong *)(param_1 + 0x3e83) + 0xb + lVar28) + fVar9);
                iVar29 = iVar25;
                if (iVar25 < iVar36) {
                  iVar29 = iVar36;
                }
                iVar30 = iVar14;
                if ((iVar29 <= iVar14) && (iVar30 = iVar25, iVar25 < iVar36)) {
                  iVar30 = iVar36;
                }
                iVar30 = iVar30 - iVar36;
                memset(_Dst_00,0,uVar23 * 8);
                lVar18 = (longlong)iVar30;
                iVar29 = (int)((double)(iVar30 + iVar26) * dVar38 + dVar11);
                if ((iVar29 == iVar30) || (iVar29 == iVar26)) {
                  *(double *)((longlong)_Dst_00 + (longlong)iVar29 * 8) =
                       dVar41 + *(double *)((longlong)_Dst_00 + (longlong)iVar29 * 8);
                }
                else {
                  lVar24 = (longlong)iVar26;
                  lVar32 = (longlong)iVar29;
                  dVar37 = (double)(iVar29 - iVar26);
                  dVar41 = dVar41 / dVar37;
                  iVar25 = iVar26;
                  if (lVar24 < lVar32) {
                    if (3 < lVar32 - lVar24) {
                      lVar35 = lVar24 * 8;
                      iVar27 = 2;
                      dVar39 = dVar41 / dVar37;
                      lVar34 = ((lVar32 - lVar24) - 4U >> 2) + 1;
                      iVar25 = iVar26 + (int)lVar34 * 4;
                      lVar24 = lVar24 + lVar34 * 4;
                      pdVar20 = (double *)((longlong)_Dst_00 + lVar35 + 0x10);
                      do {
                        iVar1 = iVar27 + -1;
                        *pdVar20 = (double)iVar27 * dVar39 + *pdVar20;
                        pdVar20[-2] = (double)(iVar27 + -2) * dVar39 + pdVar20[-2];
                        iVar2 = iVar27 + 1;
                        iVar27 = iVar27 + 4;
                        lVar34 = lVar34 + -1;
                        pdVar20[-1] = (double)iVar1 * dVar39 + pdVar20[-1];
                        pdVar20[1] = (double)iVar2 * dVar39 + pdVar20[1];
                        pdVar20 = pdVar20 + 4;
                      } while (lVar34 != 0);
                    }
                    if (lVar24 < lVar32) {
                      iVar27 = iVar25 - iVar26;
                      iVar25 = iVar25 + (iVar29 - (int)lVar24);
                      do {
                        lVar24 = lVar24 + 1;
                        *(double *)((longlong)_Dst_00 + lVar24 * 8 + -8) =
                             (double)iVar27 * (dVar41 / dVar37) +
                             *(double *)((longlong)_Dst_00 + lVar24 * 8 + -8);
                        iVar27 = iVar27 + 1;
                      } while (lVar24 < lVar32);
                    }
                  }
                  lVar24 = (longlong)iVar25;
                  if (lVar24 <= lVar18) {
                    if (3 < (lVar18 - lVar24) + 1) {
                      iVar27 = (iVar25 - iVar30) + 2;
                      lVar32 = lVar24 * 8;
                      lVar35 = ((lVar18 - lVar24) - 3U >> 2) + 1;
                      iVar25 = iVar25 + (int)lVar35 * 4;
                      lVar24 = lVar24 + lVar35 * 4;
                      dVar37 = dVar41 / (double)(iVar29 - iVar30);
                      pdVar20 = (double *)((longlong)_Dst_00 + lVar32 + 0x10);
                      do {
                        iVar1 = iVar27 + -1;
                        *pdVar20 = (double)iVar27 * dVar37 + *pdVar20;
                        pdVar20[-2] = (double)(iVar27 + -2) * dVar37 + pdVar20[-2];
                        iVar2 = iVar27 + 1;
                        iVar27 = iVar27 + 4;
                        lVar35 = lVar35 + -1;
                        pdVar20[-1] = (double)iVar1 * dVar37 + pdVar20[-1];
                        pdVar20[1] = (double)iVar2 * dVar37 + pdVar20[1];
                        pdVar20 = pdVar20 + 4;
                      } while (lVar35 != 0);
                    }
                    if (lVar24 <= lVar18) {
                      iVar25 = iVar25 - iVar30;
                      do {
                        lVar24 = lVar24 + 1;
                        *(double *)((longlong)_Dst_00 + lVar24 * 8 + -8) =
                             (double)iVar25 * (dVar41 / (double)(iVar29 - iVar30)) +
                             *(double *)((longlong)_Dst_00 + lVar24 * 8 + -8);
                        iVar25 = iVar25 + 1;
                      } while (lVar24 <= lVar18);
                    }
                  }
                }
                lVar24 = (longlong)iVar26;
                dVar37 = 0.0;
                if (lVar24 <= lVar18) {
                  if (3 < (lVar18 - lVar24) + 1) {
                    lVar32 = lVar24 * 8;
                    lVar35 = ((lVar18 - lVar24) - 3U >> 2) + 1;
                    lVar24 = lVar24 + lVar35 * 4;
                    pdVar20 = (double *)((longlong)_Dst + lVar32 + 8);
                    do {
                      pdVar19 = pdVar20 + 4;
                      lVar35 = lVar35 + -1;
                      pdVar20[-1] = *(double *)
                                     ((longlong)_Dst_00 + (-8 - (longlong)_Dst) + (longlong)pdVar20)
                                    + pdVar20[-1];
                      *pdVar20 = *(double *)
                                  ((longlong)_Dst_00 + (-0x20 - (longlong)_Dst) + (longlong)pdVar19)
                                 + *pdVar20;
                      pdVar20[1] = *(double *)
                                    ((longlong)_Dst_00 + (-0x18 - (longlong)_Dst) +
                                    (longlong)pdVar19) + pdVar20[1];
                      pdVar20[2] = *(double *)
                                    ((longlong)_Dst_00 + (-0x10 - (longlong)_Dst) +
                                    (longlong)pdVar19) + pdVar20[2];
                      pdVar20 = pdVar19;
                    } while (lVar35 != 0);
                  }
                  if (lVar24 <= lVar18) {
                    lVar18 = (lVar18 - lVar24) + 1;
                    pdVar20 = (double *)((longlong)_Dst + lVar24 * 8);
                    do {
                      lVar18 = lVar18 + -1;
                      *pdVar20 = *(double *)
                                  ((longlong)pdVar20 + ((longlong)_Dst_00 - (longlong)_Dst)) +
                                 *pdVar20;
                      pdVar20 = pdVar20 + 1;
                    } while (lVar18 != 0);
                  }
                }
                lVar18 = 0;
                if (3 < (longlong)uVar23) {
                  lVar24 = (uVar23 - 4 >> 2) + 1;
                  lVar18 = lVar24 * 4;
                  pdVar20 = (double *)((longlong)_Dst + 0x10);
                  do {
                    lVar24 = lVar24 + -1;
                    dVar37 = dVar37 + pdVar20[-2] + pdVar20[-1] + *pdVar20 + pdVar20[1];
                    pdVar20 = pdVar20 + 4;
                  } while (lVar24 != 0);
                }
                lVar24 = 0;
                for (; lVar18 < (longlong)uVar23; lVar18 = lVar18 + 1) {
                  dVar37 = dVar37 + *(double *)((longlong)_Dst + lVar18 * 8);
                }
                pfVar31 = (float *)((param_4 - param_2) + (longlong)pfVar21);
                dVar41 = 0.0;
                iVar25 = (int)(*pfVar31 * fVar10 + fVar9) - iVar36;
                iVar29 = iVar33;
                if (iVar25 < iVar33) {
                  iVar29 = iVar25;
                }
                lVar18 = (longlong)iVar29;
                if (-1 < iVar29) {
                  if (3 < lVar18 + 1) {
                    uVar22 = lVar18 + 1U >> 2;
                    lVar24 = uVar22 * 4;
                    pdVar20 = (double *)((longlong)_Dst + 0x10);
                    do {
                      uVar22 = uVar22 - 1;
                      dVar41 = dVar41 + pdVar20[-2] + pdVar20[-1] + *pdVar20 + pdVar20[1];
                      pdVar20 = pdVar20 + 4;
                    } while (uVar22 != 0);
                  }
                  for (; lVar24 <= lVar18; lVar24 = lVar24 + 1) {
                    dVar41 = dVar41 + *(double *)((longlong)_Dst + lVar24 * 8);
                  }
                }
                if (dVar37 <= 0.0) {
                  *pfVar21 = *(float *)((longlong)pfVar31 + (param_2 - param_4) + -4);
                }
                else {
                  *pfVar21 = (float)(dVar41 / dVar37);
                }
              }
              local_100 = local_100 + 2;
              local_118 = local_118 + 1;
              pfVar21 = pfVar21 + 1;
              lVar28 = lVar28 + 0x23;
            } while (local_118 < *param_1 - iVar15);
          }
          operator_delete__(_Dst);
          operator_delete__(_Dst_00);
        }
        operator_delete__(pvVar17);
      }
    }
  }
  return;
}

