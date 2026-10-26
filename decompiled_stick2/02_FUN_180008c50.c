
void FUN_180008c50(int *param_1,void *param_2,void *param_3,float *param_4,void *param_5,
                  void *param_6)

{
  float fVar1;
  longlong lVar2;
  longlong lVar3;
  longlong lVar4;
  int iVar5;
  
  if (0 < *param_1) {
    memcpy(param_2,param_3,(longlong)*param_1 << 2);
    memcpy((void *)((longlong)*param_1 * 4 + (longlong)param_2),param_4,(longlong)*param_1 * 4);
    memcpy((void *)((longlong)param_2 + (longlong)(*param_1 * 2) * 4),param_5,
           (longlong)*param_1 << 2);
    memcpy((void *)((longlong)param_2 + (longlong)(*param_1 * 3) * 4),param_6,
           (longlong)*param_1 << 2);
    iVar5 = 0;
    if (0 < *param_1) {
      lVar4 = (longlong)param_3 - (longlong)param_4;
      lVar3 = (longlong)param_5 - (longlong)param_4;
      lVar2 = (longlong)param_6 - (longlong)param_4;
      do {
        fVar1 = *(float *)PTR_DAT_180142038;
        if ((((*(float *)(lVar4 + (longlong)param_4) == fVar1) || (*param_4 == fVar1)) ||
            (*(float *)(lVar3 + (longlong)param_4) == fVar1)) ||
           (*(float *)((longlong)param_4 + lVar2) == fVar1)) {
          *(float *)(lVar4 + (longlong)param_4) = fVar1;
          *param_4 = *(float *)PTR_DAT_180142038;
          *(undefined4 *)(lVar3 + (longlong)param_4) = *(undefined4 *)PTR_DAT_180142038;
          *(undefined4 *)((longlong)param_4 + lVar2) = *(undefined4 *)PTR_DAT_180142038;
        }
        iVar5 = iVar5 + 1;
        param_4 = param_4 + 1;
      } while (iVar5 < *param_1);
    }
  }
  return;
}

