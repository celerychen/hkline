
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_180024580(int *param_1,longlong param_2,longlong param_3,longlong param_4)

{
  int iVar1;
  int iVar2;
  ushort uVar3;
  undefined1 auVar4 [16];
  undefined1 auVar5 [16];
  undefined1 auVar6 [16];
  float fVar7;
  float fVar8;
  float fVar9;
  double dVar10;
  double dVar11;
  short sVar12;
  uint uVar13;
  int iVar14;
  int iVar15;
  __uint64 _Var16;
  void *pvVar17;
  void *_Dst;
  void *_Dst_00;
  double *pdVar18;
  double *pdVar19;
  float *pfVar20;
  longlong lVar21;
  longlong lVar22;
  ulonglong uVar23;
  ulonglong uVar24;
  longlong lVar25;
  int iVar26;
  int iVar27;
  int iVar28;
  int iVar29;
  float *pfVar30;
  longlong lVar31;
  int iVar32;
  longlong lVar33;
  longlong lVar34;
  int iVar35;
  int iVar36;
  double dVar37;
  double dVar38;
  double dVar39;
  double dVar40;
  double dVar41;
  double dVar42;
  double dVar43;
  double dVar44;
  int local_114;
  int local_110;
  
  dVar10 = DAT_1800eb9c8;
  iVar15 = *param_1;
  iVar32 = 1;
  lVar21 = 1;
  dVar42 = (double)*(float *)(*(longlong *)(param_1 + 0x3e83) + 0xf);
  dVar40 = (double)*(float *)(*(longlong *)(param_1 + 0x3e83) + 0xb);
  if (1 < iVar15) {
    if (3 < iVar15 + -1) {
      pfVar20 = (float *)(*(longlong *)(param_1 + 0x3e83) + 0x2e);
      uVar13 = (iVar15 - 5U >> 2) + 1;
      uVar24 = (ulonglong)uVar13;
      iVar32 = uVar13 * 4 + 1;
      lVar21 = (ulonglong)uVar13 * 4 + 1;
      do {
        if ((double)pfVar20[1] <= dVar42) {
          dVar42 = (double)pfVar20[1];
        }
        if (dVar40 <= (double)*pfVar20) {
          dVar40 = (double)*pfVar20;
        }
        if ((double)*(float *)((longlong)pfVar20 + 0x27) <= dVar42) {
          dVar42 = (double)*(float *)((longlong)pfVar20 + 0x27);
        }
        if (dVar40 <= (double)*(float *)((longlong)pfVar20 + 0x23)) {
          dVar40 = (double)*(float *)((longlong)pfVar20 + 0x23);
        }
        if ((double)*(float *)((longlong)pfVar20 + 0x4a) <= dVar42) {
          dVar42 = (double)*(float *)((longlong)pfVar20 + 0x4a);
        }
        if (dVar40 <= (double)*(float *)((longlong)pfVar20 + 0x46)) {
          dVar40 = (double)*(float *)((longlong)pfVar20 + 0x46);
        }
        if ((double)*(float *)((longlong)pfVar20 + 0x6d) <= dVar42) {
          dVar42 = (double)*(float *)((longlong)pfVar20 + 0x6d);
        }
        if (dVar40 <= (double)*(float *)((longlong)pfVar20 + 0x69)) {
          dVar40 = (double)*(float *)((longlong)pfVar20 + 0x69);
        }
        pfVar20 = pfVar20 + 0x23;
        uVar24 = uVar24 - 1;
      } while (uVar24 != 0);
    }
    if (iVar32 < iVar15) {
      pfVar20 = (float *)(lVar21 * 0x23 + 0xb + *(longlong *)(param_1 + 0x3e83));
      uVar24 = (ulonglong)(uint)(iVar15 - iVar32);
      do {
        if ((double)pfVar20[1] <= dVar42) {
          dVar42 = (double)pfVar20[1];
        }
        if (dVar40 <= (double)*pfVar20) {
          dVar40 = (double)*pfVar20;
        }
        pfVar20 = (float *)((longlong)pfVar20 + 0x23);
        uVar24 = uVar24 - 1;
      } while (uVar24 != 0);
    }
  }
  if ((dVar42 <= DAT_1800eb7c0) && (dVar40 <= DAT_1800eb7c0)) {
    if (dVar42 < DAT_1800eb9c8) {
      dVar42 = DAT_1800eb9c8;
    }
    if (dVar40 < DAT_1800eb9c8) {
      dVar40 = DAT_1800eb9c8;
    }
    uVar3 = *(ushort *)((longlong)param_1 + 0xfda7);
    uVar24 = (ulonglong)uVar3;
    iVar32 = 100;
    local_110 = 100;
    if (((((uVar3 == 0) || (uVar3 == 1)) || (uVar3 == 2)) &&
        (iVar32 = 100, iVar14 = FUN_180010070(param_1), iVar14 == 0)) &&
       ((dVar37 = dVar40 + dVar10, _DAT_1800eba20 < dVar37 ||
        ((_DAT_1800eba18 < dVar37 && (_DAT_1800eba10 < dVar40 - dVar42)))))) {
      iVar32 = 10;
      local_110 = 10;
    }
    dVar11 = DAT_1800eba08;
    dVar37 = DAT_1800eb760;
    iVar14 = (int)(((double)iVar32 * dVar40 - DAT_1800eb760) + DAT_1800eba08);
    iVar36 = (int)((double)iVar32 * dVar42 + DAT_1800eb760 + DAT_1800eba08);
    iVar32 = iVar14 - iVar36;
    iVar35 = iVar32 + 1;
    if (0 < iVar35) {
      local_114 = 0;
      if ((50000000 < iVar15 * iVar35) &&
         (local_114 = iVar15 - (int)(50000000 / (longlong)iVar35), local_114 < 0)) {
        local_114 = 0;
      }
      iVar15 = FUN_1800a3230(param_1 + 0x3f64,uVar24 & 0xffff);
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
          uVar24 = (ulonglong)iVar35;
          auVar5._8_8_ = 0;
          auVar5._0_8_ = uVar24;
          _Var16 = SUB168(ZEXT816(8) * auVar5,0);
          if (SUB168(ZEXT816(8) * auVar5,8) != 0) {
            _Var16 = 0xffffffffffffffff;
          }
          _Dst = operator_new__(_Var16);
          memset(_Dst,0,uVar24 * 8);
          auVar6._8_8_ = 0;
          auVar6._0_8_ = uVar24;
          _Var16 = SUB168(ZEXT816(8) * auVar6,0);
          if (SUB168(ZEXT816(8) * auVar6,8) != 0) {
            _Var16 = 0xffffffffffffffff;
          }
          _Dst_00 = operator_new__(_Var16);
          dVar40 = DAT_1800eba30;
          fVar9 = DAT_1800eb804;
          dVar42 = DAT_1800eb780;
          fVar8 = DAT_1800eb768;
          fVar7 = DAT_1800eb6c8;
          lVar21 = (longlong)local_114;
          if (local_114 < *param_1) {
            param_2 = param_2 - param_3;
            pfVar20 = (float *)(param_3 + lVar21 * 4);
            pfVar30 = (float *)((longlong)pvVar17 + lVar21 * 8 + 4);
            lVar21 = lVar21 * 0x23;
            do {
              if (fVar7 <= *pfVar30) {
                dVar38 = (double)*pfVar30;
                dVar44 = (double)*(float *)(lVar21 + 0x1b + *(longlong *)(param_1 + 0x3e83));
                if ((sVar12 == 1) || (sVar12 == 0xc)) {
                  dVar38 = dVar38 / dVar42;
                }
                lVar22 = 0;
                if (3 < (longlong)uVar24) {
                  dVar41 = dVar37 - dVar44 / dVar38;
                  lVar25 = (uVar24 - 4 >> 2) + 1;
                  lVar22 = lVar25 * 4;
                  pdVar19 = (double *)((longlong)_Dst + 0x10);
                  do {
                    lVar25 = lVar25 + -1;
                    pdVar19[-2] = dVar41 * pdVar19[-2];
                    pdVar19[-1] = dVar41 * pdVar19[-1];
                    *pdVar19 = dVar41 * *pdVar19;
                    pdVar19[1] = dVar41 * pdVar19[1];
                    pdVar19 = pdVar19 + 4;
                  } while (lVar25 != 0);
                }
                if (lVar22 < (longlong)uVar24) {
                  do {
                    lVar22 = lVar22 + 1;
                    *(double *)((longlong)_Dst + lVar22 * 8 + -8) =
                         (dVar37 - dVar44 / dVar38) * *(double *)((longlong)_Dst + lVar22 * 8 + -8);
                  } while (lVar22 < (longlong)uVar24);
                }
                iVar28 = (int)((float)local_110 *
                               *(float *)(lVar21 + 0xf + *(longlong *)(param_1 + 0x3e83)) + fVar8);
                iVar15 = iVar28;
                if (iVar28 < iVar36) {
                  iVar15 = iVar36;
                }
                iVar29 = iVar14;
                if ((iVar15 <= iVar14) && (iVar29 = iVar28, iVar28 < iVar36)) {
                  iVar29 = iVar36;
                }
                iVar29 = iVar29 - iVar36;
                iVar28 = (int)((float)local_110 *
                               *(float *)(lVar21 + 0xb + *(longlong *)(param_1 + 0x3e83)) + fVar8);
                iVar15 = iVar28;
                if (iVar28 < iVar36) {
                  iVar15 = iVar36;
                }
                iVar26 = iVar14;
                if ((iVar15 <= iVar14) && (iVar26 = iVar28, iVar28 < iVar36)) {
                  iVar26 = iVar36;
                }
                iVar26 = iVar26 - iVar36;
                if ((((-1 < iVar29) && (iVar29 < iVar35)) && (-1 < iVar26)) && (iVar26 < iVar35)) {
                  memset(_Dst_00,0,uVar24 * 8);
                  lVar22 = (longlong)iVar26;
                  iVar15 = (int)((double)(iVar26 + iVar29) * DAT_1800eba00 + dVar11);
                  if ((iVar15 == iVar26) || (iVar15 == iVar29)) {
                    *(double *)((longlong)_Dst_00 + (longlong)iVar15 * 8) =
                         dVar44 + *(double *)((longlong)_Dst_00 + (longlong)iVar15 * 8);
                  }
                  else {
                    lVar25 = (longlong)iVar29;
                    lVar31 = (longlong)iVar15;
                    dVar38 = (double)(iVar15 - iVar29);
                    dVar44 = dVar44 / dVar38;
                    iVar28 = iVar29;
                    if (lVar25 < lVar31) {
                      if (3 < lVar31 - lVar25) {
                        lVar34 = lVar25 * 8;
                        iVar27 = 2;
                        dVar41 = dVar44 / dVar38;
                        lVar33 = ((lVar31 - lVar25) - 4U >> 2) + 1;
                        iVar28 = iVar29 + (int)lVar33 * 4;
                        lVar25 = lVar25 + lVar33 * 4;
                        pdVar19 = (double *)((longlong)_Dst_00 + lVar34 + 0x10);
                        do {
                          iVar1 = iVar27 + -1;
                          *pdVar19 = (double)iVar27 * dVar41 + *pdVar19;
                          pdVar19[-2] = (double)(iVar27 + -2) * dVar41 + pdVar19[-2];
                          iVar2 = iVar27 + 1;
                          iVar27 = iVar27 + 4;
                          lVar33 = lVar33 + -1;
                          pdVar19[-1] = (double)iVar1 * dVar41 + pdVar19[-1];
                          pdVar19[1] = (double)iVar2 * dVar41 + pdVar19[1];
                          pdVar19 = pdVar19 + 4;
                        } while (lVar33 != 0);
                      }
                      if (lVar25 < lVar31) {
                        iVar27 = iVar28 - iVar29;
                        iVar28 = iVar28 + (iVar15 - (int)lVar25);
                        do {
                          lVar25 = lVar25 + 1;
                          *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8) =
                               (double)iVar27 * (dVar44 / dVar38) +
                               *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8);
                          iVar27 = iVar27 + 1;
                        } while (lVar25 < lVar31);
                      }
                    }
                    lVar25 = (longlong)iVar28;
                    if (lVar25 <= lVar22) {
                      if (3 < (lVar22 - lVar25) + 1) {
                        iVar27 = (iVar28 - iVar26) + 2;
                        lVar31 = lVar25 * 8;
                        lVar34 = ((lVar22 - lVar25) - 3U >> 2) + 1;
                        dVar38 = dVar44 / (double)(iVar15 - iVar26);
                        iVar28 = iVar28 + (int)lVar34 * 4;
                        lVar25 = lVar25 + lVar34 * 4;
                        pdVar19 = (double *)((longlong)_Dst_00 + lVar31 + 0x10);
                        do {
                          iVar1 = iVar27 + -1;
                          *pdVar19 = (double)iVar27 * dVar38 + *pdVar19;
                          pdVar19[-2] = (double)(iVar27 + -2) * dVar38 + pdVar19[-2];
                          iVar2 = iVar27 + 1;
                          iVar27 = iVar27 + 4;
                          lVar34 = lVar34 + -1;
                          pdVar19[-1] = (double)iVar1 * dVar38 + pdVar19[-1];
                          pdVar19[1] = (double)iVar2 * dVar38 + pdVar19[1];
                          pdVar19 = pdVar19 + 4;
                        } while (lVar34 != 0);
                      }
                      if (lVar25 <= lVar22) {
                        iVar28 = iVar28 - iVar26;
                        do {
                          lVar25 = lVar25 + 1;
                          *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8) =
                               (double)iVar28 * (dVar44 / (double)(iVar15 - iVar26)) +
                               *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8);
                          iVar28 = iVar28 + 1;
                        } while (lVar25 <= lVar22);
                      }
                    }
                  }
                  lVar25 = (longlong)iVar29;
                  if (lVar25 <= lVar22) {
                    if (3 < (lVar22 - lVar25) + 1) {
                      lVar31 = lVar25 * 8;
                      lVar34 = ((lVar22 - lVar25) - 3U >> 2) + 1;
                      lVar25 = lVar25 + lVar34 * 4;
                      pdVar19 = (double *)((longlong)_Dst + lVar31 + 8);
                      do {
                        pdVar18 = pdVar19 + 4;
                        lVar34 = lVar34 + -1;
                        pdVar19[-1] = *(double *)
                                       ((longlong)_Dst_00 + (-8 - (longlong)_Dst) +
                                       (longlong)pdVar19) + pdVar19[-1];
                        *pdVar19 = *(double *)
                                    ((longlong)_Dst_00 + (-0x20 - (longlong)_Dst) +
                                    (longlong)pdVar18) + *pdVar19;
                        pdVar19[1] = *(double *)
                                      ((longlong)_Dst_00 + (-0x18 - (longlong)_Dst) +
                                      (longlong)pdVar18) + pdVar19[1];
                        pdVar19[2] = *(double *)
                                      ((longlong)_Dst_00 + (-0x10 - (longlong)_Dst) +
                                      (longlong)pdVar18) + pdVar19[2];
                        pdVar19 = pdVar18;
                      } while (lVar34 != 0);
                    }
                    if (lVar25 <= lVar22) {
                      lVar22 = (lVar22 - lVar25) + 1;
                      pdVar19 = (double *)((longlong)_Dst + lVar25 * 8);
                      do {
                        lVar22 = lVar22 + -1;
                        *pdVar19 = *(double *)
                                    (((longlong)_Dst_00 - (longlong)_Dst) + (longlong)pdVar19) +
                                   *pdVar19;
                        pdVar19 = pdVar19 + 1;
                      } while (lVar22 != 0);
                    }
                  }
                  lVar22 = 0;
                  dVar38 = 0.0;
                  dVar44 = 0.0;
                  iVar29 = 0;
                  iVar28 = (int)(*pfVar20 * fVar9 + fVar8) - iVar36;
                  iVar15 = iVar32;
                  if (iVar28 < iVar32) {
                    iVar15 = iVar28;
                  }
                  lVar25 = (longlong)iVar15;
                  if (-1 < iVar15) {
                    if (3 < lVar25 + 1) {
                      iVar15 = iVar36 + 1;
                      uVar23 = lVar25 + 1U >> 2;
                      iVar29 = (int)uVar23 * 4;
                      lVar22 = uVar23 * 4;
                      pdVar19 = (double *)((longlong)_Dst + 0x10);
                      do {
                        iVar28 = iVar15 + -1;
                        iVar26 = iVar15 + 1;
                        dVar38 = dVar38 + pdVar19[-2] + pdVar19[-1] + *pdVar19 + pdVar19[1];
                        dVar41 = (double)iVar15;
                        iVar27 = iVar15 + 2;
                        iVar15 = iVar15 + 4;
                        uVar23 = uVar23 - 1;
                        dVar44 = dVar44 + (double)iVar28 * dVar40 * pdVar19[-2] +
                                 dVar41 * dVar40 * pdVar19[-1] + (double)iVar26 * dVar40 * *pdVar19
                                 + (double)iVar27 * dVar40 * pdVar19[1];
                        pdVar19 = pdVar19 + 4;
                      } while (uVar23 != 0);
                    }
                    if (lVar22 <= lVar25) {
                      iVar15 = iVar36 + iVar29;
                      do {
                        dVar38 = dVar38 + *(double *)((longlong)_Dst + lVar22 * 8);
                        lVar22 = lVar22 + 1;
                        dVar44 = dVar44 + (double)iVar15 * dVar40 *
                                          *(double *)((longlong)_Dst + lVar22 * 8 + -8);
                        iVar15 = iVar15 + 1;
                      } while (lVar22 <= lVar25);
                    }
                  }
                  lVar22 = 0;
                  iVar29 = 0;
                  dVar41 = 0.0;
                  dVar43 = 0.0;
                  iVar28 = (int)(*(float *)((param_4 - param_3) + (longlong)pfVar20) * fVar9 + fVar8
                                ) - iVar36;
                  iVar15 = iVar32;
                  if (iVar28 < iVar32) {
                    iVar15 = iVar28;
                  }
                  lVar25 = (longlong)iVar15;
                  if (-1 < iVar15) {
                    if (3 < lVar25 + 1) {
                      iVar15 = iVar36 + 1;
                      uVar23 = lVar25 + 1U >> 2;
                      iVar29 = (int)uVar23 * 4;
                      lVar22 = uVar23 * 4;
                      pdVar19 = (double *)((longlong)_Dst + 0x10);
                      do {
                        iVar28 = iVar15 + -1;
                        iVar26 = iVar15 + 1;
                        dVar41 = dVar41 + pdVar19[-2] + pdVar19[-1] + *pdVar19 + pdVar19[1];
                        dVar39 = (double)iVar15;
                        iVar27 = iVar15 + 2;
                        iVar15 = iVar15 + 4;
                        uVar23 = uVar23 - 1;
                        dVar43 = dVar43 + (double)iVar28 * dVar40 * pdVar19[-2] +
                                 dVar39 * dVar40 * pdVar19[-1] + (double)iVar26 * dVar40 * *pdVar19
                                 + (double)iVar27 * dVar40 * pdVar19[1];
                        pdVar19 = pdVar19 + 4;
                      } while (uVar23 != 0);
                    }
                    if (lVar22 <= lVar25) {
                      iVar15 = iVar36 + iVar29;
                      do {
                        dVar41 = dVar41 + *(double *)((longlong)_Dst + lVar22 * 8);
                        lVar22 = lVar22 + 1;
                        dVar43 = dVar43 + (double)iVar15 * dVar40 *
                                          *(double *)((longlong)_Dst + lVar22 * 8 + -8);
                        iVar15 = iVar15 + 1;
                      } while (lVar22 <= lVar25);
                    }
                  }
                  if ((double)((ulonglong)(dVar44 - dVar43) & DAT_1800eb860) <= dVar10) {
                    if (local_114 != 0) {
                      *(undefined4 *)(param_2 + (longlong)pfVar20) =
                           *(undefined4 *)(param_2 + -4 + (longlong)pfVar20);
                    }
                  }
                  else {
                    *(float *)(param_2 + (longlong)pfVar20) =
                         (float)((dVar44 - dVar43) / (dVar38 - dVar41));
                  }
                }
              }
              local_114 = local_114 + 1;
              pfVar30 = pfVar30 + 2;
              lVar21 = lVar21 + 0x23;
              pfVar20 = pfVar20 + 1;
            } while (local_114 < *param_1);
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

