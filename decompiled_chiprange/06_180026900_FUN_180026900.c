
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_180026900(int *param_1,longlong param_2,longlong param_3,longlong param_4)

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
  longlong lVar22;
  ulonglong uVar23;
  ulonglong uVar24;
  longlong lVar25;
  int iVar26;
  int iVar27;
  int iVar28;
  int iVar29;
  int iVar30;
  float *pfVar31;
  longlong lVar32;
  int iVar33;
  longlong lVar34;
  longlong lVar35;
  longlong lVar36;
  longlong lVar37;
  double extraout_XMM0_Qa;
  double dVar38;
  double dVar39;
  double dVar40;
  double dVar41;
  double dVar42;
  int *piVar43;
  int local_130;
  int local_12c;
  float *local_118;
  longlong local_108;
  longlong local_100;
  
  iVar15 = *param_1;
  iVar33 = 1;
  lVar36 = 1;
  dVar41 = (double)*(float *)(*(longlong *)(param_1 + 0x3e83) + 0xf);
  dVar39 = (double)*(float *)(*(longlong *)(param_1 + 0x3e83) + 0xb);
  if (1 < iVar15) {
    if (3 < iVar15 + -1) {
      pfVar21 = (float *)(*(longlong *)(param_1 + 0x3e83) + 0x2e);
      uVar13 = (iVar15 - 5U >> 2) + 1;
      uVar24 = (ulonglong)uVar13;
      iVar33 = uVar13 * 4 + 1;
      lVar36 = (ulonglong)uVar13 * 4 + 1;
      do {
        if ((double)pfVar21[1] <= dVar41) {
          dVar41 = (double)pfVar21[1];
        }
        if (dVar39 <= (double)*pfVar21) {
          dVar39 = (double)*pfVar21;
        }
        if ((double)*(float *)((longlong)pfVar21 + 0x27) <= dVar41) {
          dVar41 = (double)*(float *)((longlong)pfVar21 + 0x27);
        }
        if (dVar39 <= (double)*(float *)((longlong)pfVar21 + 0x23)) {
          dVar39 = (double)*(float *)((longlong)pfVar21 + 0x23);
        }
        if ((double)*(float *)((longlong)pfVar21 + 0x4a) <= dVar41) {
          dVar41 = (double)*(float *)((longlong)pfVar21 + 0x4a);
        }
        if (dVar39 <= (double)*(float *)((longlong)pfVar21 + 0x46)) {
          dVar39 = (double)*(float *)((longlong)pfVar21 + 0x46);
        }
        if ((double)*(float *)((longlong)pfVar21 + 0x6d) <= dVar41) {
          dVar41 = (double)*(float *)((longlong)pfVar21 + 0x6d);
        }
        if (dVar39 <= (double)*(float *)((longlong)pfVar21 + 0x69)) {
          dVar39 = (double)*(float *)((longlong)pfVar21 + 0x69);
        }
        pfVar21 = pfVar21 + 0x23;
        uVar24 = uVar24 - 1;
      } while (uVar24 != 0);
    }
    if (iVar33 < iVar15) {
      pfVar21 = (float *)(lVar36 * 0x23 + 0xb + *(longlong *)(param_1 + 0x3e83));
      uVar24 = (ulonglong)(uint)(iVar15 - iVar33);
      do {
        if ((double)pfVar21[1] <= dVar41) {
          dVar41 = (double)pfVar21[1];
        }
        if (dVar39 <= (double)*pfVar21) {
          dVar39 = (double)*pfVar21;
        }
        pfVar21 = (float *)((longlong)pfVar21 + 0x23);
        uVar24 = uVar24 - 1;
      } while (uVar24 != 0);
    }
  }
  if ((dVar41 <= DAT_1800eb7c0) && (dVar39 <= DAT_1800eb7c0)) {
    if (dVar41 < DAT_1800eb9c8) {
      dVar41 = DAT_1800eb9c8;
    }
    if (dVar39 < DAT_1800eb9c8) {
      dVar39 = DAT_1800eb9c8;
    }
    uVar3 = *(ushort *)((longlong)param_1 + 0xfda7);
    uVar24 = (ulonglong)uVar3;
    iVar33 = 100;
    local_130 = 100;
    if (((((uVar3 == 0) || (uVar3 == 1)) || (uVar3 == 2)) &&
        (iVar33 = 100, iVar14 = FUN_180010070(param_1), iVar14 == 0)) &&
       ((_DAT_1800eba20 < dVar39 + extraout_XMM0_Qa ||
        ((_DAT_1800eba18 < dVar39 + extraout_XMM0_Qa && (_DAT_1800eba10 < dVar39 - dVar41)))))) {
      iVar33 = 10;
      local_130 = 10;
    }
    dVar11 = DAT_1800eba08;
    dVar8 = DAT_1800eb760;
    iVar14 = (int)(((double)iVar33 * dVar39 - DAT_1800eb760) + DAT_1800eba08);
    iVar33 = (int)((double)iVar33 * dVar41 + DAT_1800eb760 + DAT_1800eba08);
    iVar26 = iVar14 - iVar33;
    iVar27 = iVar26 + 1;
    if (0 < iVar27) {
      iVar29 = 0;
      if ((50000000 < iVar15 * iVar27) &&
         (iVar29 = iVar15 - (int)(50000000 / (longlong)iVar27), iVar29 < 0)) {
        iVar29 = 0;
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
          uVar24 = (ulonglong)iVar27;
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
          memset(_Dst_00,0,uVar24 * 8);
          dVar39 = DAT_1800eba00;
          fVar10 = DAT_1800eb804;
          dVar41 = DAT_1800eb780;
          fVar9 = DAT_1800eb768;
          fVar7 = DAT_1800eb6c8;
          iVar15 = (int)*(float *)(param_3 + -4 + (longlong)*param_1 * 4);
          local_12c = iVar15 + -1;
          if (local_12c < iVar29) {
            local_12c = iVar29;
          }
          lVar36 = (longlong)local_12c;
          if (local_12c < *param_1) {
            local_100 = lVar36 - iVar15;
            pfVar21 = (float *)(param_2 + lVar36 * 4);
            local_108 = (local_100 + 1) * 0x23;
            local_118 = (float *)((longlong)pvVar17 + local_100 * 8 + 0xc);
            piVar43 = param_1;
            do {
              local_100 = local_100 + 1;
              memset(_Dst,0,uVar24 * 8);
              memset(_Dst_00,0,uVar24 * 8);
              if (local_100 <= lVar36) {
                lVar18 = (lVar36 - local_100) + 1;
                pfVar31 = local_118;
                lVar37 = local_108;
                do {
                  if (fVar7 <= *pfVar31) {
                    dVar38 = (double)*pfVar31;
                    dVar42 = (double)*(float *)(lVar37 + 0x1b + *(longlong *)(param_1 + 0x3e83));
                    if ((sVar12 == 1) || (sVar12 == 0xc)) {
                      dVar38 = dVar38 / dVar41;
                    }
                    lVar22 = 0;
                    if (3 < (longlong)uVar24) {
                      dVar40 = dVar8 - dVar42 / dVar38;
                      lVar25 = (uVar24 - 4 >> 2) + 1;
                      lVar22 = lVar25 * 4;
                      pdVar20 = (double *)((longlong)_Dst + 0x10);
                      do {
                        lVar25 = lVar25 + -1;
                        pdVar20[-2] = dVar40 * pdVar20[-2];
                        pdVar20[-1] = dVar40 * pdVar20[-1];
                        *pdVar20 = dVar40 * *pdVar20;
                        pdVar20[1] = dVar40 * pdVar20[1];
                        pdVar20 = pdVar20 + 4;
                      } while (lVar25 != 0);
                    }
                    if (lVar22 < (longlong)uVar24) {
                      do {
                        lVar22 = lVar22 + 1;
                        *(double *)((longlong)_Dst + lVar22 * 8 + -8) =
                             (dVar8 - dVar42 / dVar38) *
                             *(double *)((longlong)_Dst + lVar22 * 8 + -8);
                      } while (lVar22 < (longlong)uVar24);
                    }
                    iVar27 = (int)((float)local_130 *
                                   *(float *)(lVar37 + 0xf + *(longlong *)(param_1 + 0x3e83)) +
                                  fVar9);
                    iVar15 = iVar27;
                    if (iVar27 < iVar33) {
                      iVar15 = iVar33;
                    }
                    iVar29 = iVar14;
                    if ((iVar15 <= iVar14) && (iVar29 = iVar27, iVar27 < iVar33)) {
                      iVar29 = iVar33;
                    }
                    iVar29 = iVar29 - iVar33;
                    iVar27 = (int)((float)local_130 *
                                   *(float *)(lVar37 + 0xb + *(longlong *)(param_1 + 0x3e83)) +
                                  fVar9);
                    iVar15 = iVar27;
                    if (iVar27 < iVar33) {
                      iVar15 = iVar33;
                    }
                    iVar30 = iVar14;
                    if ((iVar15 <= iVar14) && (iVar30 = iVar27, iVar27 < iVar33)) {
                      iVar30 = iVar33;
                    }
                    iVar30 = iVar30 - iVar33;
                    memset(_Dst_00,0,uVar24 * 8);
                    lVar22 = (longlong)iVar30;
                    iVar15 = (int)((double)(iVar30 + iVar29) * dVar39 + dVar11);
                    if ((iVar15 == iVar30) || (iVar15 == iVar29)) {
                      *(double *)((longlong)_Dst_00 + (longlong)iVar15 * 8) =
                           dVar42 + *(double *)((longlong)_Dst_00 + (longlong)iVar15 * 8);
                    }
                    else {
                      lVar25 = (longlong)iVar29;
                      lVar32 = (longlong)iVar15;
                      dVar38 = (double)(iVar15 - iVar29);
                      dVar42 = dVar42 / dVar38;
                      iVar27 = iVar29;
                      if (lVar25 < lVar32) {
                        if (3 < lVar32 - lVar25) {
                          lVar35 = lVar25 * 8;
                          iVar28 = 2;
                          dVar40 = dVar42 / dVar38;
                          lVar34 = ((lVar32 - lVar25) - 4U >> 2) + 1;
                          iVar27 = iVar29 + (int)lVar34 * 4;
                          lVar25 = lVar25 + lVar34 * 4;
                          pdVar20 = (double *)((longlong)_Dst_00 + lVar35 + 0x10);
                          do {
                            iVar1 = iVar28 + -1;
                            *pdVar20 = (double)iVar28 * dVar40 + *pdVar20;
                            pdVar20[-2] = (double)(iVar28 + -2) * dVar40 + pdVar20[-2];
                            iVar2 = iVar28 + 1;
                            iVar28 = iVar28 + 4;
                            lVar34 = lVar34 + -1;
                            pdVar20[-1] = (double)iVar1 * dVar40 + pdVar20[-1];
                            pdVar20[1] = (double)iVar2 * dVar40 + pdVar20[1];
                            pdVar20 = pdVar20 + 4;
                          } while (lVar34 != 0);
                        }
                        if (lVar25 < lVar32) {
                          iVar28 = iVar27 - iVar29;
                          iVar27 = iVar27 + (iVar15 - (int)lVar25);
                          do {
                            lVar25 = lVar25 + 1;
                            *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8) =
                                 (double)iVar28 * (dVar42 / dVar38) +
                                 *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8);
                            iVar28 = iVar28 + 1;
                          } while (lVar25 < lVar32);
                        }
                      }
                      lVar25 = (longlong)iVar27;
                      if (lVar25 <= lVar22) {
                        if (3 < (lVar22 - lVar25) + 1) {
                          iVar28 = (iVar27 - iVar30) + 2;
                          lVar32 = lVar25 * 8;
                          lVar35 = ((lVar22 - lVar25) - 3U >> 2) + 1;
                          dVar38 = dVar42 / (double)(iVar15 - iVar30);
                          iVar27 = iVar27 + (int)lVar35 * 4;
                          lVar25 = lVar25 + lVar35 * 4;
                          pdVar20 = (double *)((longlong)_Dst_00 + lVar32 + 0x10);
                          do {
                            iVar1 = iVar28 + -1;
                            *pdVar20 = (double)iVar28 * dVar38 + *pdVar20;
                            pdVar20[-2] = (double)(iVar28 + -2) * dVar38 + pdVar20[-2];
                            iVar2 = iVar28 + 1;
                            iVar28 = iVar28 + 4;
                            lVar35 = lVar35 + -1;
                            pdVar20[-1] = (double)iVar1 * dVar38 + pdVar20[-1];
                            pdVar20[1] = (double)iVar2 * dVar38 + pdVar20[1];
                            pdVar20 = pdVar20 + 4;
                          } while (lVar35 != 0);
                        }
                        if (lVar25 <= lVar22) {
                          iVar27 = iVar27 - iVar30;
                          do {
                            lVar25 = lVar25 + 1;
                            *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8) =
                                 (double)iVar27 * (dVar42 / (double)(iVar15 - iVar30)) +
                                 *(double *)((longlong)_Dst_00 + lVar25 * 8 + -8);
                            iVar27 = iVar27 + 1;
                          } while (lVar25 <= lVar22);
                        }
                      }
                    }
                    lVar25 = (longlong)iVar29;
                    piVar43 = (int *)0x0;
                    if (lVar25 <= lVar22) {
                      if (3 < (lVar22 - lVar25) + 1) {
                        lVar32 = lVar25 * 8;
                        lVar35 = ((lVar22 - lVar25) - 3U >> 2) + 1;
                        lVar25 = lVar25 + lVar35 * 4;
                        pdVar20 = (double *)((longlong)_Dst + lVar32 + 8);
                        do {
                          pdVar19 = pdVar20 + 4;
                          lVar35 = lVar35 + -1;
                          pdVar20[-1] = *(double *)
                                         ((longlong)_Dst_00 + (-8 - (longlong)_Dst) +
                                         (longlong)pdVar20) + pdVar20[-1];
                          *pdVar20 = *(double *)
                                      ((longlong)_Dst_00 + (-0x20 - (longlong)_Dst) +
                                      (longlong)pdVar19) + *pdVar20;
                          pdVar20[1] = *(double *)
                                        ((longlong)_Dst_00 + (-0x18 - (longlong)_Dst) +
                                        (longlong)pdVar19) + pdVar20[1];
                          pdVar20[2] = *(double *)
                                        ((longlong)_Dst_00 + (-0x10 - (longlong)_Dst) +
                                        (longlong)pdVar19) + pdVar20[2];
                          pdVar20 = pdVar19;
                        } while (lVar35 != 0);
                      }
                      if (lVar25 <= lVar22) {
                        lVar22 = (lVar22 - lVar25) + 1;
                        pdVar20 = (double *)((longlong)_Dst + lVar25 * 8);
                        do {
                          lVar22 = lVar22 + -1;
                          *pdVar20 = *(double *)
                                      ((longlong)pdVar20 + ((longlong)_Dst_00 - (longlong)_Dst)) +
                                     *pdVar20;
                          pdVar20 = pdVar20 + 1;
                        } while (lVar22 != 0);
                      }
                    }
                  }
                  pfVar31 = pfVar31 + 2;
                  lVar37 = lVar37 + 0x23;
                  lVar18 = lVar18 + -1;
                } while (lVar18 != 0);
              }
              lVar37 = 0;
              if (3 < (longlong)uVar24) {
                lVar18 = (uVar24 - 4 >> 2) + 1;
                lVar37 = lVar18 * 4;
                pdVar20 = (double *)((longlong)_Dst + 0x10);
                do {
                  lVar18 = lVar18 + -1;
                  piVar43 = (int *)((double)piVar43 + pdVar20[-2] + pdVar20[-1] + *pdVar20 +
                                   pdVar20[1]);
                  pdVar20 = pdVar20 + 4;
                } while (lVar18 != 0);
              }
              lVar18 = 0;
              for (; lVar37 < (longlong)uVar24; lVar37 = lVar37 + 1) {
                piVar43 = (int *)((double)piVar43 + *(double *)((longlong)_Dst + lVar37 * 8));
              }
              pfVar31 = (float *)((param_4 - param_2) + (longlong)pfVar21);
              dVar38 = 0.0;
              iVar27 = (int)(*pfVar31 * fVar10 + fVar9) - iVar33;
              iVar15 = iVar26;
              if (iVar27 < iVar26) {
                iVar15 = iVar27;
              }
              lVar37 = (longlong)iVar15;
              if (-1 < iVar15) {
                if (3 < lVar37 + 1) {
                  uVar23 = lVar37 + 1U >> 2;
                  lVar18 = uVar23 * 4;
                  pdVar20 = (double *)((longlong)_Dst + 0x10);
                  do {
                    uVar23 = uVar23 - 1;
                    dVar38 = dVar38 + pdVar20[-2] + pdVar20[-1] + *pdVar20 + pdVar20[1];
                    pdVar20 = pdVar20 + 4;
                  } while (uVar23 != 0);
                }
                for (; lVar18 <= lVar37; lVar18 = lVar18 + 1) {
                  dVar38 = dVar38 + *(double *)((longlong)_Dst + lVar18 * 8);
                }
              }
              if ((double)piVar43 <= 0.0) {
                *pfVar21 = *(float *)((longlong)pfVar31 + (param_2 - param_4) + -4);
              }
              else {
                *pfVar21 = (float)(dVar38 / (double)piVar43);
              }
              local_108 = local_108 + 0x23;
              local_118 = local_118 + 2;
              local_12c = local_12c + 1;
              lVar36 = lVar36 + 1;
              pfVar21 = pfVar21 + 1;
            } while (local_12c < *param_1);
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

