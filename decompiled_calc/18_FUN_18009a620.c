
void FUN_18009a620(longlong param_1)

{
  longlong lVar1;
  undefined4 *puVar2;
  
  *(undefined2 *)(param_1 + 0x14a790) = 0;
  memset((void *)(param_1 + 0x10),0,0x6400);
  memset((void *)(param_1 + 0x14a8c0),0,30000);
  memset((void *)(param_1 + 0x151df0),0,0x400);
  puVar2 = (undefined4 *)(param_1 + 0x13);
  lVar1 = 800;
  do {
    *(undefined2 *)((longlong)puVar2 + -3) = 0;
    *puVar2 = 0;
    *(undefined1 *)(puVar2 + 1) = 0xff;
    puVar2 = puVar2 + 8;
    lVar1 = lVar1 + -1;
  } while (lVar1 != 0);
  return;
}

