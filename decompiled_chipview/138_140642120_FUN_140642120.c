
void FUN_140642120(longlong param_1,longlong param_2,double param_3,int param_4,int param_5)

{
  int iVar1;
  uint uVar2;
  double *pdVar3;
  longlong lVar4;
  longlong lVar5;
  int iVar6;
  longlong lVar7;
  longlong lVar8;
  ulonglong uVar9;
  int iVar10;
  double dVar11;
  double dVar12;
  double dVar13;
  
  if (-1 < param_4) {
    lVar8 = (longlong)param_5;
    lVar7 = (longlong)param_4;
    if (((-1 < param_5) && (param_4 < 1000)) && (param_5 < 1000)) {
      if (*(int *)(param_1 + 0x66c) == 0) {
        param_3 = param_3 / (double)((param_4 - param_5) + 1);
        if (lVar8 <= lVar7) {
          if (3 < (lVar7 - lVar8) + 1) {
            lVar5 = lVar8 * 8;
            lVar4 = ((lVar7 - lVar8) - 3U >> 2) + 1;
            lVar8 = lVar8 + lVar4 * 4;
            pdVar3 = (double *)(param_2 + 0x10 + lVar5);
            do {
              lVar4 = lVar4 + -1;
              pdVar3[-2] = pdVar3[-2] - param_3;
              pdVar3[-1] = pdVar3[-1] - param_3;
              *pdVar3 = *pdVar3 - param_3;
              pdVar3[1] = pdVar3[1] - param_3;
              pdVar3 = pdVar3 + 4;
            } while (lVar4 != 0);
          }
          while (lVar8 <= lVar7) {
            lVar5 = lVar8 * 8;
            lVar8 = lVar8 + 1;
            *(double *)(param_2 + -8 + lVar8 * 8) = *(double *)(param_2 + lVar5) - param_3;
          }
        }
      }
      else if (*(int *)(param_1 + 0x66c) == 1) {
        iVar1 = (param_4 + param_5) / 2;
        lVar7 = (longlong)iVar1;
        if ((iVar1 == param_4) || (iVar1 == param_5)) {
          param_3 = *(double *)(param_2 + lVar7 * 8) - param_3;
          dVar13 = 0.0;
          if (0.0 <= param_3) {
            dVar13 = param_3;
          }
          *(double *)(param_2 + lVar7 * 8) = dVar13;
          return;
        }
        dVar13 = (double)(iVar1 - param_5);
        param_3 = param_3 / dVar13;
        iVar6 = param_5;
        if (lVar8 < lVar7) {
          if (3 < lVar7 - lVar8) {
            iVar10 = 2;
            pdVar3 = (double *)(param_2 + 0x10 + lVar8 * 8);
            dVar12 = param_3 / dVar13;
            lVar5 = ((lVar7 - lVar8) - 4U >> 2) + 1;
            iVar6 = param_5 + (int)lVar5 * 4;
            lVar8 = lVar8 + lVar5 * 4;
            do {
              dVar11 = pdVar3[-2] - (double)(iVar10 + -2) * dVar12;
              if (dVar11 < 0.0) {
                dVar11 = 0.0;
              }
              pdVar3[-2] = dVar11;
              dVar11 = pdVar3[-1] - (double)(iVar10 + -1) * dVar12;
              if (dVar11 < 0.0) {
                dVar11 = 0.0;
              }
              pdVar3[-1] = dVar11;
              dVar11 = *pdVar3 - (double)iVar10 * dVar12;
              if (dVar11 < 0.0) {
                dVar11 = 0.0;
              }
              *pdVar3 = dVar11;
              dVar11 = pdVar3[1] - (double)(iVar10 + 1) * dVar12;
              if (dVar11 < 0.0) {
                dVar11 = 0.0;
              }
              pdVar3[1] = dVar11;
              pdVar3 = pdVar3 + 4;
              iVar10 = iVar10 + 4;
              lVar5 = lVar5 + -1;
            } while (lVar5 != 0);
          }
          if (lVar8 < lVar7) {
            param_5 = iVar6 - param_5;
            iVar6 = iVar6 + (iVar1 - (int)lVar8);
            do {
              dVar12 = *(double *)(param_2 + lVar8 * 8) - (double)param_5 * (param_3 / dVar13);
              if (dVar12 < 0.0) {
                dVar12 = 0.0;
              }
              *(double *)(param_2 + lVar8 * 8) = dVar12;
              lVar8 = lVar8 + 1;
              param_5 = param_5 + 1;
            } while (lVar8 < lVar7);
          }
        }
        lVar8 = (longlong)iVar6;
        if (iVar6 <= param_4) {
          if (3 < (param_4 - iVar6) + 1) {
            pdVar3 = (double *)(param_2 + 0x10 + lVar8 * 8);
            iVar10 = (iVar6 - param_4) + 2;
            uVar2 = ((param_4 - iVar6) - 3U >> 2) + 1;
            uVar9 = (ulonglong)uVar2;
            iVar6 = iVar6 + uVar2 * 4;
            lVar8 = lVar8 + (ulonglong)uVar2 * 4;
            dVar13 = param_3 / (double)(iVar1 - param_4);
            do {
              dVar12 = pdVar3[-2] - (double)(iVar10 + -2) * dVar13;
              if (dVar12 < 0.0) {
                dVar12 = 0.0;
              }
              pdVar3[-2] = dVar12;
              dVar12 = pdVar3[-1] - (double)(iVar10 + -1) * dVar13;
              if (dVar12 < 0.0) {
                dVar12 = 0.0;
              }
              pdVar3[-1] = dVar12;
              dVar12 = *pdVar3 - (double)iVar10 * dVar13;
              if (dVar12 < 0.0) {
                dVar12 = 0.0;
              }
              *pdVar3 = dVar12;
              dVar12 = pdVar3[1] - (double)(iVar10 + 1) * dVar13;
              if (dVar12 < 0.0) {
                dVar12 = 0.0;
              }
              pdVar3[1] = dVar12;
              pdVar3 = pdVar3 + 4;
              iVar10 = iVar10 + 4;
              uVar9 = uVar9 - 1;
            } while (uVar9 != 0);
          }
          if (iVar6 <= param_4) {
            pdVar3 = (double *)(param_2 + lVar8 * 8);
            iVar10 = iVar6 - param_4;
            lVar8 = (longlong)((param_4 - iVar6) + 1);
            do {
              dVar13 = *pdVar3 - (double)iVar10 * (param_3 / (double)(iVar1 - param_4));
              if (dVar13 < 0.0) {
                dVar13 = 0.0;
              }
              *pdVar3 = dVar13;
              pdVar3 = pdVar3 + 1;
              iVar10 = iVar10 + 1;
              lVar8 = lVar8 + -1;
            } while (lVar8 != 0);
            return;
          }
        }
      }
    }
  }
  return;
}

