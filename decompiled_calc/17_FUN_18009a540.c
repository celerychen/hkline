
void FUN_18009a540(longlong param_1)

{
  undefined2 *puVar1;
  longlong lVar2;
  longlong lVar3;
  undefined2 *puVar4;
  
  *(undefined8 *)(param_1 + 8) = 0;
  *(undefined4 *)(param_1 + 0x14a792) = 0;
  *(undefined2 *)(param_1 + 0x14a79e) = 0;
  *(undefined8 *)(param_1 + 0x14a796) = 0;
  *(undefined8 *)(param_1 + 0x14a7a0) = 0;
  *(undefined8 *)(param_1 + 0x14a7a8) = 0;
  *(undefined8 *)(param_1 + 0x14a7b0) = 0;
  *(undefined8 *)(param_1 + 0x14a7b8) = 0;
  memset((void *)(param_1 + 0x6410),0,0xfa000);
  memset((void *)(param_1 + 0x100410),0,0x4a380);
  memset((void *)(param_1 + 0x14a7c0),0,0x100);
  puVar4 = (undefined2 *)(param_1 + 0x6429);
  lVar3 = 16000;
  do {
    lVar2 = 0x10;
    puVar1 = puVar4;
    do {
      *puVar1 = 0xffff;
      puVar1 = puVar1 + 1;
      lVar2 = lVar2 + -1;
      *(undefined1 *)(puVar4 + 0x11) = 0xff;
    } while (lVar2 != 0);
    puVar4 = puVar4 + 0x20;
    lVar3 = lVar3 + -1;
  } while (lVar3 != 0);
  *(undefined2 *)(param_1 + 0x1521f0) = 0;
  return;
}

