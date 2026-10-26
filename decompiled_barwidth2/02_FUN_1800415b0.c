
longlong FUN_1800415b0(longlong param_1,int *param_2)

{
  undefined8 *puVar1;
  undefined8 *puVar2;
  undefined8 uVar3;
  undefined8 *puVar4;
  int local_res8;
  uint uStackX_c;
  
  puVar4 = *(undefined8 **)(param_1 + 8);
  if (*(char *)((longlong)puVar4[1] + 0x21) == '\0') {
    puVar1 = (undefined8 *)puVar4[1];
    do {
      if (*(int *)(puVar1 + 3) < *param_2) {
        puVar2 = (undefined8 *)puVar1[2];
      }
      else {
        puVar2 = (undefined8 *)*puVar1;
        puVar4 = puVar1;
      }
      puVar1 = puVar2;
    } while (*(char *)((longlong)puVar2 + 0x21) == '\0');
  }
  if ((puVar4 != *(undefined8 **)(param_1 + 8)) && (*(int *)(puVar4 + 3) <= *param_2)) {
    return (longlong)puVar4 + 0x1c;
  }
  local_res8 = *param_2;
  uStackX_c = uStackX_c & 0xffffff00;
  uVar3 = FUN_180040fd0(param_1,&local_res8);
  FUN_180041190(param_1,&local_res8,puVar4,uVar3);
  return CONCAT44(uStackX_c,local_res8) + 0x1c;
}

