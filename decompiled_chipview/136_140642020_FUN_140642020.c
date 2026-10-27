
void FUN_140642020(longlong param_1)

{
  undefined8 *puVar1;
  longlong lVar2;
  
  puVar1 = (undefined8 *)(param_1 + 0x4c4);
  lVar2 = 6;
  do {
    memset((void *)puVar1[-1],0,8000);
    memset((void *)*puVar1,0,8000);
    memset((void *)puVar1[0x14],0,8000);
    memset((void *)puVar1[0x15],0,8000);
    puVar1 = (undefined8 *)((longlong)puVar1 + 0x1c);
    lVar2 = lVar2 + -1;
  } while (lVar2 != 0);
  memset(*(void **)(param_1 + 0x4b0),0,8000);
  return;
}

