
void FUN_140642550(longlong param_1,longlong param_2,double param_3,int param_4,int param_5)

{
  int iVar1;
  int iVar2;
  int iVar3;
  double *pdVar4;
  int iVar5;
  longlong lVar6;
  longlong lVar7;
  longlong lVar8;
  longlong lVar9;
  longlong lVar10;
  int iVar11;
  double dVar12;
  double dVar13;
  
  if (-1 < param_4) {
    lVar6 = (longlong)param_5;
    lVar10 = (longlong)param_4;
    if (((-1 < param_5) && (param_4 < 1000)) && (param_5 < 1000)) {
      if (*(int *)(param_1 + 0x66c) == 0) {
        param_3 = param_3 / (double)((param_4 - param_5) + 1);
        if (lVar6 <= lVar10) {
          if (3 < (lVar10 - lVar6) + 1) {
            lVar8 = lVar6 * 8;
            lVar9 = ((lVar10 - lVar6) - 3U >> 2) + 1;
            lVar6 = lVar6 + lVar9 * 4;
            pdVar4 = (double *)(param_2 + 0x10 + lVar8);
            do {
              lVar9 = lVar9 + -1;
              pdVar4[-2] = param_3 + pdVar4[-2];
              pdVar4[-1] = param_3 + pdVar4[-1];
              *pdVar4 = param_3 + *pdVar4;
              pdVar4[1] = param_3 + pdVar4[1];
              pdVar4 = pdVar4 + 4;
            } while (lVar9 != 0);
          }
          while (lVar6 <= lVar10) {
            lVar6 = lVar6 + 1;
            *(double *)(param_2 + -8 + lVar6 * 8) = param_3 + *(double *)(param_2 + -8 + lVar6 * 8);
          }
        }
      }
      else if (*(int *)(param_1 + 0x66c) == 1) {
        iVar3 = (param_4 + param_5) / 2;
        lVar8 = (longlong)iVar3;
        if ((iVar3 == param_4) || (iVar3 == param_5)) {
          *(double *)(param_2 + lVar8 * 8) = param_3 + *(double *)(param_2 + lVar8 * 8);
          return;
        }
        dVar13 = (double)(iVar3 - param_5);
        param_3 = param_3 / dVar13;
        iVar5 = param_5;
        if (lVar6 < lVar8) {
          if (3 < lVar8 - lVar6) {
            lVar9 = lVar6 * 8;
            dVar12 = param_3 / dVar13;
            iVar11 = 2;
            lVar7 = ((lVar8 - lVar6) - 4U >> 2) + 1;
            iVar5 = param_5 + (int)lVar7 * 4;
            lVar6 = lVar6 + lVar7 * 4;
            pdVar4 = (double *)(param_2 + 0x10 + lVar9);
            do {
              iVar1 = iVar11 + -1;
              *pdVar4 = (double)iVar11 * dVar12 + *pdVar4;
              pdVar4[-2] = (double)(iVar11 + -2) * dVar12 + pdVar4[-2];
              iVar2 = iVar11 + 1;
              iVar11 = iVar11 + 4;
              lVar7 = lVar7 + -1;
              pdVar4[-1] = (double)iVar1 * dVar12 + pdVar4[-1];
              pdVar4[1] = (double)iVar2 * dVar12 + pdVar4[1];
              pdVar4 = pdVar4 + 4;
            } while (lVar7 != 0);
          }
          if (lVar6 < lVar8) {
            param_5 = iVar5 - param_5;
            iVar5 = iVar5 + (iVar3 - (int)lVar6);
            do {
              lVar6 = lVar6 + 1;
              *(double *)(param_2 + -8 + lVar6 * 8) =
                   (double)param_5 * (param_3 / dVar13) + *(double *)(param_2 + -8 + lVar6 * 8);
              param_5 = param_5 + 1;
            } while (lVar6 < lVar8);
          }
        }
        lVar6 = (longlong)iVar5;
        if (lVar6 <= lVar10) {
          if (3 < (lVar10 - lVar6) + 1) {
            iVar11 = (iVar5 - param_4) + 2;
            lVar8 = lVar6 * 8;
            lVar9 = ((lVar10 - lVar6) - 3U >> 2) + 1;
            dVar13 = param_3 / (double)(iVar3 - param_4);
            iVar5 = iVar5 + (int)lVar9 * 4;
            lVar6 = lVar6 + lVar9 * 4;
            pdVar4 = (double *)(param_2 + 0x10 + lVar8);
            do {
              iVar1 = iVar11 + -1;
              *pdVar4 = (double)iVar11 * dVar13 + *pdVar4;
              pdVar4[-2] = (double)(iVar11 + -2) * dVar13 + pdVar4[-2];
              iVar2 = iVar11 + 1;
              iVar11 = iVar11 + 4;
              lVar9 = lVar9 + -1;
              pdVar4[-1] = (double)iVar1 * dVar13 + pdVar4[-1];
              pdVar4[1] = (double)iVar2 * dVar13 + pdVar4[1];
              pdVar4 = pdVar4 + 4;
            } while (lVar9 != 0);
          }
          if (lVar6 <= lVar10) {
            iVar5 = iVar5 - param_4;
            do {
              lVar6 = lVar6 + 1;
              *(double *)(param_2 + -8 + lVar6 * 8) =
                   (double)iVar5 * (param_3 / (double)(iVar3 - param_4)) +
                   *(double *)(param_2 + -8 + lVar6 * 8);
              iVar5 = iVar5 + 1;
            } while (lVar6 <= lVar10);
            return;
          }
        }
      }
    }
  }
  return;
}

