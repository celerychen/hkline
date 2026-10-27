
double FUN_140642960(longlong param_1,int param_2)

{
  int iVar1;
  longlong lVar2;
  double dVar3;
  float fVar4;
  
  lVar2 = (longlong)param_2;
  if ((DAT_14098b338 < (double)*(float *)(*(longlong *)(param_1 + 0x2a0) + lVar2 * 4)) &&
     (param_2 < *(int *)(param_1 + 0x2b0))) {
    iVar1 = FUN_1402083c0(DAT_140da021c);
    if (iVar1 == 0) {
      dVar3 = (double)FUN_1406420c0(param_1,param_2);
      if (DAT_140a95f30 <
          (dVar3 * (double)*(float *)(param_1 + 0x668)) /
          (double)(*(float *)(*(longlong *)(param_1 + 0x2a0) + lVar2 * 4) * DAT_1409ab100)) {
        return DAT_140a95f30;
      }
      dVar3 = (double)FUN_1406420c0(param_1,param_2);
      fVar4 = *(float *)(param_1 + 0x668);
    }
    else {
      dVar3 = (double)FUN_1406420c0(param_1,param_2);
      if (DAT_140a95f30 <
          (dVar3 * (double)(*(float *)(param_1 + 0x668) / DAT_14097f0b4)) /
          (double)(*(float *)(*(longlong *)(param_1 + 0x2a0) + lVar2 * 4) * DAT_1409ab100)) {
        return DAT_140a95f30;
      }
      dVar3 = (double)FUN_1406420c0(param_1,param_2);
      fVar4 = *(float *)(param_1 + 0x668) / DAT_14097f0b4;
    }
    return (dVar3 * (double)fVar4) /
           (double)(*(float *)(*(longlong *)(param_1 + 0x2a0) + lVar2 * 4) * DAT_1409ab100);
  }
  return DAT_14097f0b8;
}

