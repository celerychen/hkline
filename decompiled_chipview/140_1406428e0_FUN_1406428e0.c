
int FUN_1406428e0(longlong param_1)

{
  longlong lVar1;
  short *psVar2;
  int iVar3;
  
  iVar3 = 0x31;
  lVar1 = 0x31;
  psVar2 = (short *)(param_1 + 0x316);
  do {
    if ((int)*psVar2 <= *(int *)(param_1 + 0x6fc)) {
      memcpy(*(void **)(param_1 + 0x4a8),*(void **)(param_1 + 0x318 + (longlong)iVar3 * 8),8000);
      return (int)*(short *)(param_1 + 0x2b4 + (longlong)iVar3 * 2);
    }
    iVar3 = iVar3 + -1;
    psVar2 = psVar2 + -1;
    lVar1 = lVar1 + -1;
  } while (-1 < lVar1);
  return 0;
}

