
void FUN_180008b00(int *param_1,void *param_2,void *param_3,float *param_4,void *param_5,
                  void *param_6,void *param_7)

{
  float fVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lVar5;
  longlong lVar6;
  
  if (0 < *param_1) {
    memcpy(param_2,param_3,(longlong)*param_1 << 2);
    memcpy((void *)((longlong)*param_1 * 4 + (longlong)param_2),param_4,(longlong)*param_1 * 4);
    memcpy((void *)((longlong)param_2 + (longlong)(*param_1 * 2) * 4),param_5,
           (longlong)*param_1 << 2);
    memcpy((void *)((longlong)param_2 + (longlong)(*param_1 * 3) * 4),param_6,
           (longlong)*param_1 << 2);
    memcpy((void *)((longlong)param_2 + (longlong)(*param_1 << 2) * 4),param_7,
           (longlong)*param_1 << 2);
    iVar2 = 0;
    if (0 < *param_1) {
      lVar3 = (longlong)param_3 - (longlong)param_4;
      lVar5 = (longlong)param_5 - (longlong)param_4;
      lVar6 = (longlong)param_6 - (longlong)param_4;
      lVar4 = (longlong)param_2 - (longlong)param_4;
      do {
        fVar1 = *(float *)PTR_DAT_180142038;
        if ((((*(float *)(lVar3 + (longlong)param_4) == fVar1) || (*param_4 == fVar1)) ||
            (*(float *)(lVar5 + (longlong)param_4) == fVar1)) ||
           (*(float *)(lVar6 + (longlong)param_4) == fVar1)) {
          *(undefined4 *)(lVar4 + (longlong)param_4) = 0;
        }
        iVar2 = iVar2 + 1;
        param_4 = param_4 + 1;
      } while (iVar2 < *param_1);
    }
  }
  return;
}

