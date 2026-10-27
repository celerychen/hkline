
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_180025280(int *param_1,longlong param_2,longlong param_3)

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
  int iVar30;
  int iVar31;
  float *pfVar32;
  float *pfVar33;
  longlong lVar34;
  longlong lVar35;
  longlong lVar36;
  int iVar37;
  double dVar38;
  double dVar39;
  double dVar40;
  double dVar41;
  double dVar42;
  double dVar43;
  int local_118;
  int local_fc;
  
  dVar10 = DAT_1800eb9c8;
  iVar15 = *param_1;
  iVar31 = 1;
  lVar21 = 1;
  dVar42 = (double)*(float *)(*(longlong *)(param_1 + 0x3e83) + 0xf);
  dVar40 = (double)*(float *)(*(longlong *)(param_1 + 0x3e83) + 0xb);
  if (1 < iVar15) {
    if (3 < iVar15 + -1) {
      pfVar20 = (float *)(*(longlong *)(param_1 + 0x3e83) + 0x2e);
      uVar13 = (iVar15 - 5U >> 2) + 1;
      uVar24 = (ulonglong)uVar13;
      iVar31 = uVar13 * 4 + 1;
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
    if (iVar31 < iVar15) {
      pfVar20 = (float *)(lVar21 * 0x23 + 0xb + *(longlong *)(param_1 + 0x3e83));
      uVar24 = (ulonglong)(uint)(iVar15 - iVar31);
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
    iVar31 = 100;
    local_fc = 100;
    if (((((uVar3 == 0) || (uVar3 == 1)) || (uVar3 == 2)) &&
        (iVar31 = 100, iVar14 = FUN_180010070(param_1), iVar14 == 0)) &&
       ((dVar38 = dVar40 + dVar10, _DAT_1800eba20 < dVar38 ||
        ((_DAT_1800eba18 < dVar38 && (_DAT_1800eba10 < dVar40 - dVar42)))))) {
      iVar31 = 10;
      local_fc = 10;
    }
    dVar11 = DAT_1800eba08;
    dVar38 = DAT_1800eb760;
    iVar14 = (int)(((double)iVar31 * dVar40 - DAT_1800eb760) + DAT_1800eba08);
    iVar37 = (int)((double)iVar31 * dVar42 + DAT_1800eb760 + DAT_1800eba08);
    iVar31 = iVar14 - iVar37;
    iVar28 = iVar31 + 1;
    if (0 < iVar28) {
      local_118 = 0;
      if ((50000000 < iVar15 * iVar28) &&
         (local_118 = iVar15 - (int)(50000000 / (longlong)iVar28), local_118 < 0)) {
        local_118 = 0;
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
          uVar24 = (ulonglong)iVar28;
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
          dVar40 = DAT_1800eba00;
          fVar9 = DAT_1800eb804;
          dVar42 = DAT_1800eb780;
          fVar8 = DAT_1800eb768;
          fVar7 = DAT_1800eb6c8;
          lVar21 = (longlong)local_118;
          if (local_118 < *param_1) {
            pfVar20 = (float *)(param_2 + lVar21 * 4);
            pfVar33 = (float *)((longlong)pvVar17 + lVar21 * 8 + 4);
            lVar21 = lVar21 * 0x23;
            do {
              if (fVar7 <= *pfVar33) {
                dVar39 = (double)*pfVar33;
                dVar43 = (double)*(float *)(lVar21 + 0x1b + *(longlong *)(param_1 + 0x3e83));
                if ((sVar12 == 1) || (sVar12 == 0xc)) {
                  dVar39 = dVar39 / dVar42;
                }
                lVar22 = 0;
                if (3 < (longlong)uVar24) {
                  dVar41 = dVar38 - dVar43 / dVar39;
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
                         (dVar38 - dVar43 / dVar39) * *(double *)((longlong)_Dst + lVar22 * 8 + -8);
                  } while (lVar22 < (longlong)uVar24);
                }
                iVar29 = (int)((float)local_fc *
                               *(float *)(lVar21 + 0xf + *(longlong *)(param_1 + 0x3e83)) + fVar8);
                iVar15 = iVar29;
                if (iVar29 < iVar37) {
                  iVar15 = iVar37;
                }
                iVar30 = iVar14;
                if ((iVar15 <= iVar14) && (iVar30 = iVar29, iVar29 < iVar37)) {
                  iVar30 = iVar37;
                }
                iVar30 = iVar30 - iVar37;
                iVar29 = (int)((float)local_fc *
                               *(float *)(lVar21 + 0xb + *(longlong *)(param_1 + 0x3e83)) + fVar8);
                iVar15 = iVar29;
                if (iVar29 < iVar37) {
                  iVar15 = iVar37;
                }
                iVar26 = iVar14;
                if ((iVar15 <= iVar14) && (iVar26 = iVar29, iVar29 < iVar37)) {
                  iVar26 = iVar37;
                }
                iVar26 = iVar26 - iVar37;
                if ((((-1 < iVar30) && (iVar30 < iVar28)) && (-1 < iVar26)) && (iVar26 < iVar28)) {
                  memset(_Dst_00,0,uVar24 * 8);
                  lVar22 = (longlong)iVar26;
                  iVar15 = (int)((double)(iVar26 + iVar30) * dVar40 + dVar11);
                  if ((iVar15 == iVar26) || (iVar15 == iVar30)) {
                    *(double *)((longlong)_Dst_00 + (longlong)iVar15 * 8) =
                         dVar43 + *(double *)((longlong)_Dst_00 + (longlong)iVar15 * 8);
                  }
                  else {
                    lVar25 = (longlong)iVar30;
                    lVar34 = (longlong)iVar15;
                    dVar39 = (double)(iVar15 - iVar30);
                    dVar43 = dVar43 / dVar39;
                    iVar29 = iVar30;
                    if (lVar25 < lVar34) {
                      if (3 < lVar34 - lVar25) {
                        lVar36 = lVar25 * 8;
                        iVar27 = 2;
                        dVar41 = dVar43 / dVar39;
                        lVar35 = ((lVar34 - lVar25) - 4U >> 2) + 1;
                        iVar29 = iVar30 + (int)lVar35 * 4;
                        lVar25 = lVar25 + lVar35 * 4;
                        pdVar19 = (double *)((longlong)_Dst_00 + lVar36 + 0x10);
                        do {
                          iVar1 = iVar27 + -1;
                          *pdVar19 = (double)iVar27 * dVar41 + *pdVar19;
                          pdVar19[-2] = (double)(iVar27 + -2) * dVar41 + pdVar19[-2];
                          iVar2 = iVar27 + 1;
                          iVar27 = iVar27 + 4;
                          lVar35 = lVar35 + -1;
                          pdVar19[-1] = (double)iVar1 * dVar41 + pdVar19[-1];
                          pdVar19[1] = (double)iVar2 * dVar41 + pdVar19[1];
                          pdVar19 = pdVar19 + 4;
                        } while (lVar35 != 0);
                      }
                      if (lVar25 < lVar34) {
                        iVar27 = iVar29 - iVar30;
                        iVar29 = iVar29 + (iVar15 - (int)lVar25);
                        do {
                          lVar25 = lVar25 + 1;
                          *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8) =
                               (double)iVar27 * (dVar43 / dVar39) +
                               *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8);
                          iVar27 = iVar27 + 1;
                        } while (lVar25 < lVar34);
                      }
                    }
                    lVar25 = (longlong)iVar29;
                    if (lVar25 <= lVar22) {
                      if (3 < (lVar22 - lVar25) + 1) {
                        iVar27 = (iVar29 - iVar26) + 2;
                        lVar34 = lVar25 * 8;
                        lVar36 = ((lVar22 - lVar25) - 3U >> 2) + 1;
                        dVar39 = dVar43 / (double)(iVar15 - iVar26);
                        iVar29 = iVar29 + (int)lVar36 * 4;
                        lVar25 = lVar25 + lVar36 * 4;
                        pdVar19 = (double *)((longlong)_Dst_00 + lVar34 + 0x10);
                        do {
                          iVar1 = iVar27 + -1;
                          *pdVar19 = (double)iVar27 * dVar39 + *pdVar19;
                          pdVar19[-2] = (double)(iVar27 + -2) * dVar39 + pdVar19[-2];
                          iVar2 = iVar27 + 1;
                          iVar27 = iVar27 + 4;
                          lVar36 = lVar36 + -1;
                          pdVar19[-1] = (double)iVar1 * dVar39 + pdVar19[-1];
                          pdVar19[1] = (double)iVar2 * dVar39 + pdVar19[1];
                          pdVar19 = pdVar19 + 4;
                        } while (lVar36 != 0);
                      }
                      if (lVar25 <= lVar22) {
                        iVar29 = iVar29 - iVar26;
                        do {
                          lVar25 = lVar25 + 1;
                          *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8) =
                               (double)iVar29 * (dVar43 / (double)(iVar15 - iVar26)) +
                               *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8);
                          iVar29 = iVar29 + 1;
                        } while (lVar25 <= lVar22);
                      }
                    }
                  }
                  lVar25 = (longlong)iVar30;
                  dVar39 = 0.0;
                  if (lVar25 <= lVar22) {
                    if (3 < (lVar22 - lVar25) + 1) {
                      lVar34 = lVar25 * 8;
                      lVar36 = ((lVar22 - lVar25) - 3U >> 2) + 1;
                      lVar25 = lVar25 + lVar36 * 4;
                      pdVar19 = (double *)((longlong)_Dst + lVar34 + 8);
                      do {
                        pdVar18 = pdVar19 + 4;
                        lVar36 = lVar36 + -1;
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
                      } while (lVar36 != 0);
                    }
                    if (lVar25 <= lVar22) {
                      lVar22 = (lVar22 - lVar25) + 1;
                      pdVar19 = (double *)((longlong)_Dst + lVar25 * 8);
                      do {
                        lVar22 = lVar22 + -1;
                        *pdVar19 = *(double *)
                                    ((longlong)pdVar19 + ((longlong)_Dst_00 - (longlong)_Dst)) +
                                   *pdVar19;
                        pdVar19 = pdVar19 + 1;
                      } while (lVar22 != 0);
                    }
                  }
                  lVar22 = 0;
                  if (3 < (longlong)uVar24) {
                    lVar25 = (uVar24 - 4 >> 2) + 1;
                    lVar22 = lVar25 * 4;
                    pdVar19 = (double *)((longlong)_Dst + 0x10);
                    do {
                      lVar25 = lVar25 + -1;
                      dVar39 = dVar39 + pdVar19[-2] + pdVar19[-1] + *pdVar19 + pdVar19[1];
                      pdVar19 = pdVar19 + 4;
                    } while (lVar25 != 0);
                  }
                  lVar25 = 0;
                  for (; lVar22 < (longlong)uVar24; lVar22 = lVar22 + 1) {
                    dVar39 = dVar39 + *(double *)((longlong)_Dst + lVar22 * 8);
                  }
                  pfVar32 = (float *)((param_3 - param_2) + (longlong)pfVar20);
                  dVar43 = 0.0;
                  iVar29 = (int)(*pfVar32 * fVar9 + fVar8) - iVar37;
                  iVar15 = iVar31;
                  if (iVar29 < iVar31) {
                    iVar15 = iVar29;
                  }
                  lVar22 = (longlong)iVar15;
                  if (-1 < iVar15) {
                    if (3 < lVar22 + 1) {
                      uVar23 = lVar22 + 1U >> 2;
                      lVar25 = uVar23 * 4;
                      pdVar19 = (double *)((longlong)_Dst + 0x10);
                      do {
                        uVar23 = uVar23 - 1;
                        dVar43 = dVar43 + pdVar19[-2] + pdVar19[-1] + *pdVar19 + pdVar19[1];
                        pdVar19 = pdVar19 + 4;
                      } while (uVar23 != 0);
                    }
                    for (; lVar25 <= lVar22; lVar25 = lVar25 + 1) {
                      dVar43 = dVar43 + *(double *)((longlong)_Dst + lVar25 * 8);
                    }
                  }
                  if (dVar39 <= dVar10) {
                    if (local_118 != 0) {
                      *pfVar20 = *(float *)((longlong)pfVar32 + (param_2 - param_3) + -4);
                    }
                  }
                  else {
                    *pfVar20 = (float)(dVar43 / dVar39);
                  }
                }
              }
              local_118 = local_118 + 1;
              pfVar33 = pfVar33 + 2;
              lVar21 = lVar21 + 0x23;
              pfVar20 = pfVar20 + 1;
            } while (local_118 < *param_1);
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

