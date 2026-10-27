
void FUN_180028400(int *param_1,void *param_2,void *param_3,longlong param_4)

{
  int iVar1;
  undefined4 *puVar2;
  uint uVar3;
  float fVar4;
  undefined1 *puVar5;
  undefined1 *puVar6;
  ulonglong uVar7;
  float fVar8;
  undefined4 *puVar9;
  undefined1 *puVar10;
  uint uVar11;
  float *pfVar12;
  longlong lVar13;
  int iVar14;
  uint uVar15;
  int iVar16;
  ulonglong uVar17;
  longlong lVar18;
  longlong lVar19;
  undefined4 *puVar20;
  longlong lVar21;
  longlong lVar22;
  longlong lVar23;
  ulonglong uVar24;
  float *pfVar25;
  int iVar26;
  uint uVar27;
  int iVar28;
  uint uVar29;
  uint uVar30;
  float fVar31;
  float fVar32;
  float fVar33;
  float fVar34;
  float fVar35;
  undefined4 *local_res8;
  longlong local_b0;
  longlong local_a8;
  longlong local_a0;
  longlong local_98;
  longlong local_90;
  
  if (0 < *param_1) {
    memset(param_2,0,(longlong)*param_1 << 2);
    fVar8 = DAT_1800eb8f8;
    uVar7 = DAT_1800eb860;
    fVar4 = DAT_1800eb6c8;
    iVar14 = *param_1;
    fVar32 = *(float *)(param_4 + -4 + (longlong)iVar14 * 4);
    iVar26 = (int)*(float *)((longlong)param_3 + (longlong)iVar14 * 4 + -4);
    uVar24 = 0;
    if (0.0 <= (fVar32 - (float)(double)((ulonglong)(double)fVar32 & DAT_1800eb860) * DAT_1800eb8f8)
               - DAT_1800eb6c8) {
      iVar14 = iVar14 + -2;
      local_res8 = (undefined4 *)0x0;
      if (-1 < iVar14) {
        pfVar12 = (float *)((longlong)param_3 + (longlong)iVar14 * 4);
        uVar17 = uVar24;
        do {
          if (9 < (int)uVar17) break;
          if (((*pfVar12 == *(float *)PTR_DAT_180142038) ||
              (fVar31 = *pfVar12 - pfVar12[1], DAT_1800eb6c8 <= fVar31)) ||
             (fVar31 <= DAT_1800eb72c)) {
            iVar26 = 4;
            break;
          }
          pfVar12 = pfVar12 + -1;
          uVar17 = (ulonglong)((int)uVar17 + 1);
          iVar14 = iVar14 + -1;
        } while (-1 < iVar14);
      }
      FUN_1800163f0(param_1,&local_res8);
      puVar9 = local_res8;
      if (local_res8 != (undefined4 *)0x0) {
        if (iVar26 == 0) {
          uVar17 = uVar24;
          puVar20 = local_res8;
          if (0 < *param_1) {
            do {
              uVar11 = (int)uVar17 + 1;
              puVar2 = (undefined4 *)(*(longlong *)(param_1 + 0x3e83) + 7 + uVar24);
              uVar24 = uVar24 + 0x23;
              *puVar20 = *puVar2;
              uVar17 = (ulonglong)uVar11;
              puVar20 = puVar20 + 1;
            } while ((int)uVar11 < *param_1);
          }
        }
        else if (iVar26 == 1) {
          uVar17 = uVar24;
          puVar20 = local_res8;
          if (0 < *param_1) {
            do {
              uVar11 = (int)uVar17 + 1;
              puVar2 = (undefined4 *)(*(longlong *)(param_1 + 0x3e83) + 0xb + uVar24);
              uVar24 = uVar24 + 0x23;
              *puVar20 = *puVar2;
              uVar17 = (ulonglong)uVar11;
              puVar20 = puVar20 + 1;
            } while ((int)uVar11 < *param_1);
          }
        }
        else if (iVar26 == 2) {
          uVar17 = uVar24;
          puVar20 = local_res8;
          if (0 < *param_1) {
            do {
              uVar11 = (int)uVar17 + 1;
              puVar2 = (undefined4 *)(*(longlong *)(param_1 + 0x3e83) + 0xf + uVar24);
              uVar24 = uVar24 + 0x23;
              *puVar20 = *puVar2;
              uVar17 = (ulonglong)uVar11;
              puVar20 = puVar20 + 1;
            } while ((int)uVar11 < *param_1);
          }
        }
        else if (iVar26 == 3) {
          uVar17 = uVar24;
          puVar20 = local_res8;
          if (0 < *param_1) {
            do {
              uVar11 = (int)uVar17 + 1;
              puVar2 = (undefined4 *)(*(longlong *)(param_1 + 0x3e83) + 0x13 + uVar24);
              uVar24 = uVar24 + 0x23;
              *puVar20 = *puVar2;
              uVar17 = (ulonglong)uVar11;
              puVar20 = puVar20 + 1;
            } while ((int)uVar11 < *param_1);
          }
        }
        else {
          memcpy(local_res8,param_3,(longlong)*param_1 << 2);
        }
        iVar14 = *param_1;
        uVar11 = FUN_180001180(puVar9,iVar14);
        fVar31 = DAT_1800eb804;
        iVar14 = iVar14 + -1;
        uVar24 = (ulonglong)(int)uVar11;
        uVar17 = (ulonglong)uVar11;
        uVar27 = uVar11 + 1;
        if ((int)uVar27 < iVar14) {
          pfVar12 = (float *)(puVar9 + (int)uVar27);
          uVar15 = -uVar27;
          do {
            if ((uint)uVar17 != uVar11) break;
            fVar35 = (float)puVar9[uVar24];
            if ((float)(double)((ulonglong)(double)(*pfVar12 - fVar35) & uVar7) * DAT_1800eb804 <
                fVar35 * fVar32) {
              uVar17 = (ulonglong)uVar11;
            }
            else if (*pfVar12 <= fVar35) {
              uVar17 = (ulonglong)uVar15;
            }
            else {
              uVar17 = (ulonglong)uVar27;
            }
            uVar27 = uVar27 + 1;
            uVar15 = uVar15 - 1;
            pfVar12 = pfVar12 + 1;
          } while ((int)uVar27 < *param_1 + -1);
        }
        lVar13 = (longlong)(int)uVar27;
        uVar15 = (uint)uVar17;
        lVar21 = (longlong)(int)uVar15;
        if ((int)uVar27 < iVar14) {
          local_a8 = -lVar13;
          local_a0 = lVar13 * 4;
          local_b0 = lVar13 * -4;
          pfVar12 = (float *)(puVar9 + lVar13);
          uVar30 = -uVar27;
          uVar29 = -uVar15;
          lVar18 = lVar21 * -4;
          lVar23 = lVar18;
          local_98 = local_a0;
          local_90 = local_b0;
          uVar3 = uVar27;
          do {
            fVar35 = *pfVar12;
            iVar26 = (int)uVar24;
            lVar22 = (longlong)iVar26;
            fVar34 = (float)(double)((ulonglong)(double)fVar35 & uVar7) * fVar8;
            fVar33 = fVar34 + fVar35 + fVar4;
            iVar14 = (int)uVar17;
            if ((fVar33 <= pfVar12[-1]) || (fVar33 < pfVar12[1] || fVar33 == pfVar12[1])) {
              fVar34 = (fVar35 - fVar34) - fVar4;
              if ((fVar34 < pfVar12[-1]) && (fVar34 < pfVar12[1])) {
                if (iVar14 < 1) {
                  if (fVar33 <= *(float *)(lVar23 + (longlong)puVar9)) goto LAB_180028af8;
                }
                else {
                  fVar33 = (float)puVar9[lVar21];
                  if (fVar33 * fVar32 <
                      (float)(double)((ulonglong)(double)((fVar33 - fVar35) * fVar31) & uVar7) *
                      fVar8 + (fVar33 - fVar35) * fVar31 + fVar4) {
                    fVar35 = (float)puVar9[lVar22];
                    iVar28 = iVar26 + 1;
                    lVar18 = (longlong)iVar28;
                    *(float *)((longlong)param_2 + lVar22 * 4) = fVar35;
                    fVar35 = (fVar33 - fVar35) / (float)(iVar14 - iVar26);
                    uVar24 = uVar17;
                    if (lVar18 <= lVar21) {
                      if (3 < (lVar21 - lVar18) + 1) {
                        lVar23 = lVar18 * 4;
                        iVar14 = iVar28 - iVar26;
                        lVar19 = ((lVar21 - lVar18) - 3U >> 2) + 1;
                        iVar28 = iVar28 + (int)lVar19 * 4;
                        lVar18 = lVar18 + lVar19 * 4;
                        pfVar25 = (float *)((longlong)param_2 + lVar23 + 8);
                        iVar14 = iVar14 + 2;
                        do {
                          pfVar25[-2] = (float)(iVar14 + -2) * fVar35 + (float)puVar9[lVar22];
                          lVar19 = lVar19 + -1;
                          pfVar25[-1] = (float)(iVar14 + -1) * fVar35 + (float)puVar9[lVar22];
                          *pfVar25 = (float)iVar14 * fVar35 + (float)puVar9[lVar22];
                          pfVar25[1] = (float)(iVar14 + 1) * fVar35 + (float)puVar9[lVar22];
                          pfVar25 = pfVar25 + 4;
                          iVar14 = iVar14 + 4;
                        } while (lVar19 != 0);
                      }
                      if (lVar18 <= lVar21) {
                        iVar14 = iVar28 - iVar26;
                        do {
                          lVar18 = lVar18 + 1;
                          *(float *)((longlong)param_2 + lVar18 * 4 + -4) =
                               (float)iVar14 * fVar35 + (float)puVar9[lVar22];
                          iVar14 = iVar14 + 1;
                        } while (lVar18 <= lVar21);
                      }
                    }
LAB_180028af8:
                    uVar17 = (ulonglong)uVar30;
                    lVar18 = local_a0;
                    lVar23 = local_98;
                    lVar21 = local_a8;
                    uVar29 = uVar3;
                  }
                }
              }
            }
            else if (iVar14 < 0) {
              fVar33 = *(float *)(lVar23 + (longlong)puVar9);
              if (fVar33 * fVar32 <
                  (float)(double)((ulonglong)(double)((fVar35 - fVar33) * fVar31) & uVar7) * fVar8 +
                  (fVar35 - fVar33) * fVar31 + fVar4) {
                fVar35 = (float)puVar9[lVar22];
                iVar28 = uVar29 - 1;
                fVar34 = *(float *)(lVar18 + (longlong)puVar9);
                *(float *)(lVar18 + (longlong)param_2) = fVar33;
                lVar21 = (longlong)iVar28;
                fVar35 = (fVar35 - fVar34) / (float)(int)(uVar29 - iVar26);
                if (lVar22 <= lVar21) {
                  if (3 < (lVar21 - lVar22) + 1) {
                    iVar26 = (uVar29 - 2) + iVar14;
                    lVar18 = lVar21 * 4;
                    lVar19 = ((lVar21 - lVar22) - 3U >> 2) + 1;
                    iVar28 = iVar28 + (int)lVar19 * -4;
                    lVar21 = lVar21 + lVar19 * -4;
                    pfVar25 = (float *)((longlong)param_2 + lVar18 + -8);
                    do {
                      iVar16 = iVar26 + -1;
                      fVar33 = (float)iVar26;
                      iVar1 = iVar26 + -2;
                      pfVar25[2] = *(float *)(lVar23 + (longlong)puVar9) -
                                   (float)(iVar26 + 1) * fVar35;
                      iVar26 = iVar26 + -4;
                      lVar19 = lVar19 + -1;
                      pfVar25[1] = *(float *)(lVar23 + (longlong)puVar9) - fVar33 * fVar35;
                      *pfVar25 = *(float *)(lVar23 + (longlong)puVar9) - (float)iVar16 * fVar35;
                      pfVar25[-1] = *(float *)(lVar23 + (longlong)puVar9) - (float)iVar1 * fVar35;
                      pfVar25 = pfVar25 + -4;
                    } while (lVar19 != 0);
                  }
                  if (lVar22 <= lVar21) {
                    iVar14 = iVar28 + iVar14;
                    do {
                      lVar21 = lVar21 + -1;
                      *(float *)((longlong)param_2 + lVar21 * 4 + 4) =
                           *(float *)(lVar23 + (longlong)puVar9) - (float)iVar14 * fVar35;
                      iVar14 = iVar14 + -1;
                    } while (lVar22 <= lVar21);
                  }
                }
                uVar24 = (ulonglong)uVar29;
                uVar17 = (ulonglong)uVar27;
                lVar18 = local_90;
                lVar23 = local_b0;
                lVar21 = lVar13;
                uVar29 = uVar30;
              }
            }
            else if ((float)puVar9[lVar21] <= (fVar35 - fVar34) - fVar4) {
              uVar17 = (ulonglong)uVar27;
              lVar18 = local_90;
              lVar23 = local_b0;
              lVar21 = lVar13;
              uVar29 = uVar30;
            }
            uVar15 = (uint)uVar17;
            uVar11 = (uint)uVar24;
            uVar3 = uVar3 + 1;
            local_b0 = local_b0 + -4;
            local_a8 = local_a8 + -1;
            local_a0 = local_a0 + 4;
            local_98 = local_98 + 4;
            local_90 = local_90 + -4;
            lVar13 = lVar13 + 1;
            pfVar12 = pfVar12 + 1;
            uVar27 = uVar27 + 1;
            uVar30 = uVar30 - 1;
          } while ((int)uVar27 < *param_1 + -1);
        }
        iVar14 = *param_1;
        if (iVar14 + -2 <= (int)((uVar15 ^ (int)uVar15 >> 0x1f) - ((int)uVar15 >> 0x1f))) {
          if ((0 < (int)uVar15) &&
             (fVar32 = (float)(double)((ulonglong)(double)(float)puVar9[(longlong)iVar14 + -1] &
                                      uVar7) * fVar8 + (float)puVar9[(longlong)iVar14 + -1] + fVar4,
             (float)puVar9[(int)uVar15] <= fVar32 && fVar32 != (float)puVar9[(int)uVar15])) {
            uVar15 = iVar14 - 1;
          }
          if (((int)uVar15 < 0) &&
             (((float)puVar9[(longlong)iVar14 + -1] -
              (float)(double)((ulonglong)(double)(float)puVar9[(longlong)iVar14 + -1] & uVar7) *
              fVar8) - fVar4 < (float)puVar9[-(longlong)(int)uVar15])) {
            uVar15 = 1 - iVar14;
          }
        }
        lVar13 = (longlong)(int)uVar15;
        lVar21 = (longlong)(int)uVar11;
        if ((int)uVar15 < 1) {
          fVar32 = (float)puVar9[lVar21];
          iVar14 = -uVar15;
          iVar26 = iVar14 + -1;
          fVar31 = (float)puVar9[iVar14];
          *(undefined4 *)((longlong)param_2 + (longlong)iVar14 * 4) = puVar9[-lVar13];
          lVar18 = (longlong)iVar26;
          fVar32 = (fVar32 - fVar31) / (float)(int)(iVar14 - uVar11);
          if (lVar21 <= lVar18) {
            if (3 < (lVar18 - lVar21) + 1) {
              iVar14 = -2;
              pfVar25 = (float *)(puVar9 + -lVar13);
              lVar23 = lVar18 * 4;
              lVar22 = ((lVar18 - lVar21) - 3U >> 2) + 1;
              iVar26 = iVar26 + (int)lVar22 * -4;
              lVar18 = lVar18 + lVar22 * -4;
              pfVar12 = (float *)((longlong)param_2 + lVar23 + -8);
              do {
                iVar28 = iVar14 + -1;
                fVar31 = (float)iVar14;
                iVar16 = iVar14 + -2;
                pfVar12[2] = *pfVar25 - (float)(iVar14 + 1) * fVar32;
                iVar14 = iVar14 + -4;
                lVar22 = lVar22 + -1;
                pfVar12[1] = *pfVar25 - fVar31 * fVar32;
                *pfVar12 = *pfVar25 - (float)iVar28 * fVar32;
                pfVar12[-1] = *pfVar25 - (float)iVar16 * fVar32;
                pfVar12 = pfVar12 + -4;
              } while (lVar22 != 0);
            }
            if (lVar21 <= lVar18) {
              iVar14 = iVar26 + uVar15;
              do {
                lVar18 = lVar18 + -1;
                *(float *)((longlong)param_2 + lVar18 * 4 + 4) =
                     (float)puVar9[-lVar13] - (float)iVar14 * fVar32;
                iVar14 = iVar14 + -1;
              } while (lVar21 <= lVar18);
            }
          }
        }
        else {
          fVar32 = (float)puVar9[lVar21];
          fVar31 = (float)puVar9[lVar13];
          iVar14 = uVar11 + 1;
          lVar18 = (longlong)iVar14;
          *(float *)((longlong)param_2 + lVar21 * 4) = fVar32;
          fVar32 = (fVar31 - fVar32) / (float)(int)(uVar15 - uVar11);
          if (lVar18 <= lVar13) {
            if (3 < (lVar13 - lVar18) + 1) {
              lVar23 = lVar18 * 4;
              iVar26 = iVar14 - uVar11;
              lVar22 = ((lVar13 - lVar18) - 3U >> 2) + 1;
              iVar14 = iVar14 + (int)lVar22 * 4;
              lVar18 = lVar18 + lVar22 * 4;
              pfVar12 = (float *)((longlong)param_2 + lVar23 + 8);
              iVar26 = iVar26 + 2;
              do {
                pfVar12[-2] = (float)(iVar26 + -2) * fVar32 + (float)puVar9[lVar21];
                lVar22 = lVar22 + -1;
                pfVar12[-1] = (float)(iVar26 + -1) * fVar32 + (float)puVar9[lVar21];
                *pfVar12 = (float)iVar26 * fVar32 + (float)puVar9[lVar21];
                pfVar12[1] = (float)(iVar26 + 1) * fVar32 + (float)puVar9[lVar21];
                pfVar12 = pfVar12 + 4;
                iVar26 = iVar26 + 4;
              } while (lVar22 != 0);
            }
            if (lVar18 <= lVar13) {
              iVar14 = iVar14 - uVar11;
              do {
                lVar18 = lVar18 + 1;
                *(float *)((longlong)param_2 + lVar18 * 4 + -4) =
                     (float)iVar14 * fVar32 + (float)puVar9[lVar21];
                iVar14 = iVar14 + 1;
              } while (lVar18 <= lVar13);
            }
          }
        }
        iVar14 = *param_1;
        iVar28 = (uVar15 ^ (int)uVar15 >> 0x1f) - ((int)uVar15 >> 0x1f);
        iVar26 = iVar14 + -1;
        if (iVar28 < iVar26) {
          fVar32 = (float)puVar9[(longlong)iVar14 + -1];
          lVar21 = (longlong)iVar28;
          fVar31 = (float)puVar9[lVar21];
          if ((float)(double)((ulonglong)(double)fVar32 & uVar7) * fVar8 + fVar32 + fVar4 <= fVar31)
          {
            iVar14 = iVar14 + -2;
            lVar13 = (longlong)iVar14;
            fVar4 = (float)puVar9[iVar26];
            *(float *)((longlong)param_2 + (longlong)iVar26 * 4) = fVar32;
            fVar32 = (fVar31 - fVar4) / (float)(iVar26 - iVar28);
            if (lVar21 <= lVar13) {
              if (3 < (lVar13 - lVar21) + 1) {
                lVar18 = lVar13 * 4;
                lVar23 = ((lVar13 - lVar21) - 3U >> 2) + 1;
                lVar13 = lVar13 + lVar23 * -4;
                pfVar12 = (float *)((longlong)param_2 + lVar18 + -8);
                do {
                  pfVar12[2] = (float)((*param_1 - iVar14) + -1) * fVar32 +
                               (float)puVar9[(longlong)*param_1 + -1];
                  pfVar12[1] = (float)(*param_1 - iVar14) * fVar32 +
                               (float)puVar9[(longlong)*param_1 + -1];
                  *pfVar12 = (float)((*param_1 - iVar14) + 1) * fVar32 +
                             (float)puVar9[(longlong)*param_1 + -1];
                  iVar26 = *param_1 - iVar14;
                  iVar14 = iVar14 + -4;
                  lVar23 = lVar23 + -1;
                  pfVar12[-1] = (float)(iVar26 + 2) * fVar32 +
                                (float)puVar9[(longlong)*param_1 + -1];
                  pfVar12 = pfVar12 + -4;
                } while (lVar23 != 0);
              }
              while (lVar21 <= lVar13) {
                lVar13 = lVar13 + -1;
                iVar26 = *param_1 - iVar14;
                iVar14 = iVar14 + -1;
                *(float *)((longlong)param_2 + lVar13 * 4 + 4) =
                     (float)(iVar26 + -1) * fVar32 + (float)puVar9[(longlong)*param_1 + -1];
              }
            }
          }
          else {
            *(float *)((longlong)param_2 + lVar21 * 4) = fVar31;
            iVar26 = iVar28 + 1;
            if (iVar26 < *param_1) {
              pfVar12 = (float *)((longlong)param_2 + (longlong)iVar26 * 4);
              iVar16 = iVar26 - iVar28;
              do {
                iVar26 = iVar26 + 1;
                *pfVar12 = (float)iVar16 * ((fVar32 - fVar31) / (float)((iVar14 - iVar28) + -1)) +
                           (float)puVar9[lVar21];
                pfVar12 = pfVar12 + 1;
                iVar16 = iVar16 + 1;
              } while (iVar26 < *param_1);
            }
          }
        }
        puVar10 = *(undefined1 **)(param_1 + 0x3f5f);
        puVar6 = *(undefined1 **)(param_1 + 0x3f5f);
        while (puVar5 = puVar10, puVar5 != (undefined1 *)0x0) {
          if (*(undefined4 **)(puVar5 + 5) == puVar9) {
            *puVar5 = 0;
            if (puVar5 == *(undefined1 **)(param_1 + 0x3f5f)) {
              return;
            }
            *(undefined8 *)(puVar6 + 0xd) = *(undefined8 *)(puVar5 + 0xd);
            *(undefined8 *)(puVar5 + 0xd) = *(undefined8 *)(param_1 + 0x3f5f);
            *(undefined1 **)(param_1 + 0x3f5f) = puVar5;
            return;
          }
          puVar6 = puVar5;
          puVar10 = *(undefined1 **)(puVar5 + 0xd);
        }
      }
    }
  }
  return;
}

