
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1800234e0(int *param_1,longlong param_2,longlong param_3)

{
  int iVar1;
  int iVar2;
  ushort uVar3;
  undefined1 auVar4 [16];
  undefined1 auVar5 [16];
  undefined1 auVar6 [16];
  float fVar7;
  float fVar8;
  double dVar9;
  double dVar10;
  short sVar11;
  uint uVar12;
  int iVar13;
  int iVar14;
  __uint64 _Var15;
  void *pvVar16;
  void *_Dst;
  void *_Dst_00;
  double *pdVar17;
  double *pdVar18;
  ulonglong uVar19;
  float *pfVar20;
  longlong lVar21;
  ulonglong uVar22;
  ulonglong uVar23;
  longlong lVar24;
  int iVar25;
  int iVar26;
  int iVar27;
  int iVar28;
  int iVar29;
  longlong lVar30;
  longlong lVar31;
  float *pfVar32;
  longlong lVar33;
  longlong lVar34;
  int iVar35;
  double dVar36;
  double dVar37;
  double dVar38;
  double dVar39;
  double dVar40;
  double dVar41;
  double dVar42;
  double dVar43;
  int local_res20;
  int local_118;
  
  dVar9 = DAT_1800eb9c8;
  iVar14 = *param_1;
  lVar30 = (longlong)iVar14;
  iVar29 = 1;
  dVar36 = (double)*(float *)(param_3 + -4 + lVar30 * 4) / DAT_1800eb780;
  if ((DAT_1800eb9c8 <= dVar36) && (dVar36 <= _DAT_1800eba28)) {
    lVar21 = 1;
    dVar42 = (double)*(float *)(*(longlong *)(param_1 + 0x3e83) + 0xf);
    dVar43 = (double)*(float *)(*(longlong *)(param_1 + 0x3e83) + 0xb);
    if (1 < iVar14) {
      if (3 < iVar14 + -1) {
        pfVar20 = (float *)(*(longlong *)(param_1 + 0x3e83) + 0x2e);
        uVar12 = (iVar14 - 5U >> 2) + 1;
        uVar23 = (ulonglong)uVar12;
        iVar29 = uVar12 * 4 + 1;
        lVar21 = (ulonglong)uVar12 * 4 + 1;
        do {
          if ((double)pfVar20[1] <= dVar42) {
            dVar42 = (double)pfVar20[1];
          }
          if (dVar43 <= (double)*pfVar20) {
            dVar43 = (double)*pfVar20;
          }
          if ((double)*(float *)((longlong)pfVar20 + 0x27) <= dVar42) {
            dVar42 = (double)*(float *)((longlong)pfVar20 + 0x27);
          }
          if (dVar43 <= (double)*(float *)((longlong)pfVar20 + 0x23)) {
            dVar43 = (double)*(float *)((longlong)pfVar20 + 0x23);
          }
          if ((double)*(float *)((longlong)pfVar20 + 0x4a) <= dVar42) {
            dVar42 = (double)*(float *)((longlong)pfVar20 + 0x4a);
          }
          if (dVar43 <= (double)*(float *)((longlong)pfVar20 + 0x46)) {
            dVar43 = (double)*(float *)((longlong)pfVar20 + 0x46);
          }
          if ((double)*(float *)((longlong)pfVar20 + 0x6d) <= dVar42) {
            dVar42 = (double)*(float *)((longlong)pfVar20 + 0x6d);
          }
          if (dVar43 <= (double)*(float *)((longlong)pfVar20 + 0x69)) {
            dVar43 = (double)*(float *)((longlong)pfVar20 + 0x69);
          }
          pfVar20 = pfVar20 + 0x23;
          uVar23 = uVar23 - 1;
        } while (uVar23 != 0);
      }
      if (iVar29 < iVar14) {
        pfVar20 = (float *)(lVar21 * 0x23 + 0xb + *(longlong *)(param_1 + 0x3e83));
        uVar23 = (ulonglong)(uint)(iVar14 - iVar29);
        do {
          if ((double)pfVar20[1] <= dVar42) {
            dVar42 = (double)pfVar20[1];
          }
          if (dVar43 <= (double)*pfVar20) {
            dVar43 = (double)*pfVar20;
          }
          pfVar20 = (float *)((longlong)pfVar20 + 0x23);
          uVar23 = uVar23 - 1;
        } while (uVar23 != 0);
      }
    }
    if ((dVar42 <= DAT_1800eb7c0) && (dVar43 <= DAT_1800eb7c0)) {
      if (dVar42 < DAT_1800eb9c8) {
        dVar42 = DAT_1800eb9c8;
      }
      if (dVar43 < DAT_1800eb9c8) {
        dVar43 = DAT_1800eb9c8;
      }
      uVar3 = *(ushort *)((longlong)param_1 + 0xfda7);
      uVar23 = (ulonglong)uVar3;
      iVar29 = 100;
      local_118 = 100;
      if (((uVar3 == 0) || (uVar3 == 1)) || (uVar3 == 2)) {
        iVar29 = 100;
        iVar13 = FUN_180010070(param_1);
        iVar14 = (int)lVar30;
        if ((iVar13 == 0) &&
           ((dVar37 = dVar43 + dVar9, _DAT_1800eba20 < dVar37 ||
            ((_DAT_1800eba18 < dVar37 && (_DAT_1800eba10 < dVar43 - dVar42)))))) {
          iVar29 = 10;
          local_118 = 10;
        }
      }
      dVar10 = DAT_1800eba08;
      dVar37 = DAT_1800eb760;
      iVar13 = (int)(((double)iVar29 * dVar43 - DAT_1800eb760) + DAT_1800eba08);
      iVar35 = (int)((double)iVar29 * dVar42 + DAT_1800eb760 + DAT_1800eba08);
      iVar29 = (iVar13 - iVar35) + 1;
      if (0 < iVar29) {
        local_res20 = 0;
        if ((50000000 < iVar14 * iVar29) &&
           (local_res20 = iVar14 - (int)(50000000 / (longlong)iVar29), local_res20 < 0)) {
          local_res20 = 0;
        }
        iVar14 = FUN_1800a3230(param_1 + 0x3f64,uVar23 & 0xffff);
        if (iVar14 == 0) {
          sVar11 = FUN_180012920(param_1,*(undefined2 *)((longlong)param_1 + 0xfda7),
                                 param_1 + 0x3f64);
          auVar4._8_8_ = 0;
          auVar4._0_8_ = (longlong)*param_1;
          _Var15 = SUB168(ZEXT816(8) * auVar4,0);
          if (SUB168(ZEXT816(8) * auVar4,8) != 0) {
            _Var15 = 0xffffffffffffffff;
          }
          pvVar16 = operator_new__(_Var15);
          iVar14 = FUN_180012790(param_1,pvVar16);
          if (iVar14 != 0) {
            uVar23 = (ulonglong)iVar29;
            auVar5._8_8_ = 0;
            auVar5._0_8_ = uVar23;
            _Var15 = SUB168(ZEXT816(8) * auVar5,0);
            if (SUB168(ZEXT816(8) * auVar5,8) != 0) {
              _Var15 = 0xffffffffffffffff;
            }
            _Dst = operator_new__(_Var15);
            memset(_Dst,0,uVar23 * 8);
            auVar6._8_8_ = 0;
            auVar6._0_8_ = uVar23;
            _Var15 = SUB168(ZEXT816(8) * auVar6,0);
            if (SUB168(ZEXT816(8) * auVar6,8) != 0) {
              _Var15 = 0xffffffffffffffff;
            }
            _Dst_00 = operator_new__(_Var15);
            fVar8 = DAT_1800eb768;
            fVar7 = DAT_1800eb6c8;
            lVar30 = (longlong)local_res20;
            if (local_res20 < *param_1) {
              pfVar20 = (float *)(param_2 + lVar30 * 4);
              pfVar32 = (float *)((longlong)pvVar16 + lVar30 * 8 + 4);
              lVar30 = lVar30 * 0x23;
              dVar40 = 0.0;
              do {
                if (*pfVar32 <= fVar7) {
LAB_180023f0e:
                  *pfVar20 = (float)dVar40;
                }
                else {
                  dVar38 = (double)*pfVar32;
                  dVar41 = (double)*(float *)(lVar30 + 0x1b + *(longlong *)(param_1 + 0x3e83));
                  if ((sVar11 == 1) || (sVar11 == 0xc)) {
                    dVar38 = dVar38 / DAT_1800eb780;
                  }
                  lVar21 = 0;
                  if (3 < (longlong)uVar23) {
                    dVar39 = dVar37 - dVar41 / dVar38;
                    lVar24 = (uVar23 - 4 >> 2) + 1;
                    lVar21 = lVar24 * 4;
                    pdVar18 = (double *)((longlong)_Dst + 0x10);
                    do {
                      lVar24 = lVar24 + -1;
                      pdVar18[-2] = dVar39 * pdVar18[-2];
                      pdVar18[-1] = dVar39 * pdVar18[-1];
                      *pdVar18 = dVar39 * *pdVar18;
                      pdVar18[1] = dVar39 * pdVar18[1];
                      pdVar18 = pdVar18 + 4;
                    } while (lVar24 != 0);
                  }
                  if (lVar21 < (longlong)uVar23) {
                    do {
                      lVar21 = lVar21 + 1;
                      *(double *)((longlong)_Dst + lVar21 * 8 + -8) =
                           (dVar37 - dVar41 / dVar38) *
                           *(double *)((longlong)_Dst + lVar21 * 8 + -8);
                    } while (lVar21 < (longlong)uVar23);
                  }
                  iVar27 = (int)((float)local_118 *
                                 *(float *)(lVar30 + 0xf + *(longlong *)(param_1 + 0x3e83)) + fVar8)
                  ;
                  iVar14 = iVar27;
                  if (iVar27 < iVar35) {
                    iVar14 = iVar35;
                  }
                  iVar28 = iVar13;
                  if ((iVar14 <= iVar13) && (iVar28 = iVar27, iVar27 < iVar35)) {
                    iVar28 = iVar35;
                  }
                  iVar28 = iVar28 - iVar35;
                  iVar27 = (int)((float)local_118 *
                                 *(float *)(lVar30 + 0xb + *(longlong *)(param_1 + 0x3e83)) + fVar8)
                  ;
                  iVar14 = iVar27;
                  if (iVar27 < iVar35) {
                    iVar14 = iVar35;
                  }
                  iVar25 = iVar13;
                  if ((iVar14 <= iVar13) && (iVar25 = iVar27, iVar27 < iVar35)) {
                    iVar25 = iVar35;
                  }
                  iVar25 = iVar25 - iVar35;
                  if ((((-1 < iVar28) && (iVar28 < iVar29)) && (-1 < iVar25)) && (iVar25 < iVar29))
                  {
                    memset(_Dst_00,0,uVar23 * 8);
                    lVar21 = (longlong)iVar25;
                    iVar14 = (int)((double)(iVar25 + iVar28) * DAT_1800eba00 + dVar10);
                    if ((iVar14 == iVar25) || (iVar14 == iVar28)) {
                      *(double *)((longlong)_Dst_00 + (longlong)iVar14 * 8) =
                           dVar41 + *(double *)((longlong)_Dst_00 + (longlong)iVar14 * 8);
                    }
                    else {
                      lVar24 = (longlong)iVar28;
                      lVar31 = (longlong)iVar14;
                      dVar40 = (double)(iVar14 - iVar28);
                      dVar41 = dVar41 / dVar40;
                      iVar27 = iVar28;
                      if (lVar24 < lVar31) {
                        if (3 < lVar31 - lVar24) {
                          lVar34 = lVar24 * 8;
                          iVar26 = 2;
                          dVar38 = dVar41 / dVar40;
                          lVar33 = ((lVar31 - lVar24) - 4U >> 2) + 1;
                          iVar27 = iVar28 + (int)lVar33 * 4;
                          lVar24 = lVar24 + lVar33 * 4;
                          pdVar18 = (double *)((longlong)_Dst_00 + lVar34 + 0x10);
                          do {
                            iVar1 = iVar26 + -1;
                            *pdVar18 = (double)iVar26 * dVar38 + *pdVar18;
                            pdVar18[-2] = (double)(iVar26 + -2) * dVar38 + pdVar18[-2];
                            iVar2 = iVar26 + 1;
                            iVar26 = iVar26 + 4;
                            lVar33 = lVar33 + -1;
                            pdVar18[-1] = (double)iVar1 * dVar38 + pdVar18[-1];
                            pdVar18[1] = (double)iVar2 * dVar38 + pdVar18[1];
                            pdVar18 = pdVar18 + 4;
                          } while (lVar33 != 0);
                        }
                        if (lVar24 < lVar31) {
                          iVar26 = iVar27 - iVar28;
                          iVar27 = iVar27 + (iVar14 - (int)lVar24);
                          do {
                            lVar24 = lVar24 + 1;
                            *(double *)((longlong)_Dst_00 + lVar24 * 8 + -8) =
                                 (double)iVar26 * (dVar41 / dVar40) +
                                 *(double *)((longlong)_Dst_00 + lVar24 * 8 + -8);
                            iVar26 = iVar26 + 1;
                          } while (lVar24 < lVar31);
                        }
                      }
                      lVar24 = (longlong)iVar27;
                      if (lVar24 <= lVar21) {
                        if (3 < (lVar21 - lVar24) + 1) {
                          iVar26 = (iVar27 - iVar25) + 2;
                          lVar31 = lVar24 * 8;
                          lVar34 = ((lVar21 - lVar24) - 3U >> 2) + 1;
                          dVar40 = dVar41 / (double)(iVar14 - iVar25);
                          iVar27 = iVar27 + (int)lVar34 * 4;
                          lVar24 = lVar24 + lVar34 * 4;
                          pdVar18 = (double *)((longlong)_Dst_00 + lVar31 + 0x10);
                          do {
                            iVar1 = iVar26 + -1;
                            *pdVar18 = (double)iVar26 * dVar40 + *pdVar18;
                            pdVar18[-2] = (double)(iVar26 + -2) * dVar40 + pdVar18[-2];
                            iVar2 = iVar26 + 1;
                            iVar26 = iVar26 + 4;
                            lVar34 = lVar34 + -1;
                            pdVar18[-1] = (double)iVar1 * dVar40 + pdVar18[-1];
                            pdVar18[1] = (double)iVar2 * dVar40 + pdVar18[1];
                            pdVar18 = pdVar18 + 4;
                          } while (lVar34 != 0);
                        }
                        if (lVar24 <= lVar21) {
                          iVar27 = iVar27 - iVar25;
                          do {
                            lVar24 = lVar24 + 1;
                            *(double *)((longlong)_Dst_00 + lVar24 * 8 + -8) =
                                 (double)iVar27 * (dVar41 / (double)(iVar14 - iVar25)) +
                                 *(double *)((longlong)_Dst_00 + lVar24 * 8 + -8);
                            iVar27 = iVar27 + 1;
                          } while (lVar24 <= lVar21);
                        }
                      }
                    }
                    lVar24 = (longlong)iVar28;
                    dVar38 = 0.0;
                    if (lVar24 <= lVar21) {
                      if (3 < (lVar21 - lVar24) + 1) {
                        lVar31 = lVar24 * 8;
                        lVar34 = ((lVar21 - lVar24) - 3U >> 2) + 1;
                        lVar24 = lVar24 + lVar34 * 4;
                        pdVar18 = (double *)((longlong)_Dst + lVar31 + 8);
                        do {
                          pdVar17 = pdVar18 + 4;
                          lVar34 = lVar34 + -1;
                          pdVar18[-1] = *(double *)
                                         ((longlong)_Dst_00 + (-8 - (longlong)_Dst) +
                                         (longlong)pdVar18) + pdVar18[-1];
                          *pdVar18 = *(double *)
                                      ((longlong)_Dst_00 + (-0x20 - (longlong)_Dst) +
                                      (longlong)pdVar17) + *pdVar18;
                          pdVar18[1] = *(double *)
                                        ((longlong)_Dst_00 + (-0x18 - (longlong)_Dst) +
                                        (longlong)pdVar17) + pdVar18[1];
                          pdVar18[2] = *(double *)
                                        ((longlong)_Dst_00 + (-0x10 - (longlong)_Dst) +
                                        (longlong)pdVar17) + pdVar18[2];
                          pdVar18 = pdVar17;
                        } while (lVar34 != 0);
                      }
                      if (lVar24 <= lVar21) {
                        lVar21 = (lVar21 - lVar24) + 1;
                        pdVar18 = (double *)((longlong)_Dst + lVar24 * 8);
                        do {
                          lVar21 = lVar21 + -1;
                          *pdVar18 = *(double *)
                                      ((longlong)pdVar18 + ((longlong)_Dst_00 - (longlong)_Dst)) +
                                     *pdVar18;
                          pdVar18 = pdVar18 + 1;
                        } while (lVar21 != 0);
                      }
                    }
                    lVar21 = 0;
                    if (3 < (longlong)uVar23) {
                      lVar24 = (uVar23 - 4 >> 2) + 1;
                      lVar21 = lVar24 * 4;
                      pdVar18 = (double *)((longlong)_Dst + 0x10);
                      do {
                        lVar24 = lVar24 + -1;
                        dVar38 = dVar38 + pdVar18[-2] + pdVar18[-1] + *pdVar18 + pdVar18[1];
                        pdVar18 = pdVar18 + 4;
                      } while (lVar24 != 0);
                    }
                    uVar19 = 0;
                    for (; lVar21 < (longlong)uVar23; lVar21 = lVar21 + 1) {
                      dVar38 = dVar38 + *(double *)((longlong)_Dst + lVar21 * 8);
                    }
                    dVar41 = 0.0;
                    dVar40 = 0.0;
                    if (0 < (longlong)uVar23) {
                      uVar22 = uVar19;
                      do {
                        dVar41 = dVar41 + *(double *)((longlong)_Dst + uVar19 * 8);
                        if (dVar38 * dVar36 - dVar9 < dVar41) {
                          dVar40 = ((dVar43 - dVar42) * (double)(int)uVar22) / (double)iVar29 +
                                   dVar42;
                          break;
                        }
                        uVar19 = uVar19 + 1;
                        uVar22 = (ulonglong)((int)uVar22 + 1);
                        dVar40 = 0.0;
                      } while ((longlong)uVar19 < (longlong)uVar23);
                    }
                    goto LAB_180023f0e;
                  }
                }
                local_res20 = local_res20 + 1;
                pfVar32 = pfVar32 + 2;
                lVar30 = lVar30 + 0x23;
                pfVar20 = pfVar20 + 1;
              } while (local_res20 < *param_1);
            }
            operator_delete__(_Dst);
            operator_delete__(_Dst_00);
          }
          operator_delete__(pvVar16);
        }
      }
    }
  }
  return;
}

