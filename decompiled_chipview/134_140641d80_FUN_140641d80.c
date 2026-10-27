
void FUN_140641d80(longlong param_1)

{
  undefined8 *puVar1;
  longlong lVar2;
  
  if (*(void **)(param_1 + 0x4b0) != (void *)0x0) {
    operator_delete(*(void **)(param_1 + 0x4b0));
    *(undefined8 *)(param_1 + 0x4b0) = 0;
  }
  if (*(void **)(param_1 + 0x4a8) != (void *)0x0) {
    operator_delete(*(void **)(param_1 + 0x4a8));
    *(undefined8 *)(param_1 + 0x4a8) = 0;
  }
  puVar1 = (undefined8 *)(param_1 + 0x4bc);
  lVar2 = 6;
  do {
    memset((void *)puVar1[1],0,8000);
    memset((void *)*puVar1,0,8000);
    puVar1[2] = 0;
    memset((void *)puVar1[0x16],0,8000);
    memset((void *)puVar1[0x15],0,8000);
    puVar1[0x17] = 0;
    puVar1 = (undefined8 *)((longlong)puVar1 + 0x1c);
    lVar2 = lVar2 + -1;
  } while (lVar2 != 0);
  puVar1 = (undefined8 *)(param_1 + 0x318);
  lVar2 = 0x32;
  do {
    if ((void *)*puVar1 != (void *)0x0) {
      operator_delete((void *)*puVar1);
      *puVar1 = 0;
    }
    puVar1 = puVar1 + 1;
    lVar2 = lVar2 + -1;
  } while (lVar2 != 0);
  if (*(void **)(param_1 + 0x2a0) != (void *)0x0) {
    operator_delete(*(void **)(param_1 + 0x2a0));
    *(undefined8 *)(param_1 + 0x2a0) = 0;
  }
  return;
}

