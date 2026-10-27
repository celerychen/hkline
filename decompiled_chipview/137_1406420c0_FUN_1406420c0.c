
double FUN_1406420c0(longlong param_1,int param_2)

{
  int iVar1;
  double dVar2;
  
  iVar1 = FUN_1402083c0(DAT_140da021c);
  dVar2 = (double)FUN_14020abc0((longlong)param_2 * 0x20 + *(longlong *)(param_1 + 0x2a8),
                                *(undefined4 *)(param_1 + 0xf4));
  if (iVar1 != 0) {
    dVar2 = dVar2 * DAT_140984ab0;
  }
  return dVar2;
}

