
undefined8 * FUN_14063f200(longlong param_1,undefined8 *param_2,void *param_3,char param_4)

{
  char cVar1;
  undefined8 *puVar2;
  undefined8 *puVar3;
  undefined8 *puVar4;
  undefined8 *puVar5;
  bool bVar6;
  undefined1 local_res8 [8];
  
  puVar5 = *(undefined8 **)(param_1 + 8);
  bVar6 = true;
  if (*(char *)((longlong)puVar5[1] + 0x21) == '\0') {
    puVar4 = (undefined8 *)puVar5[1];
    do {
      puVar5 = puVar4;
      if (param_4 == '\0') {
        bVar6 = *(int *)((longlong)param_3 + 0x18) < *(int *)(puVar5 + 3);
      }
      else {
        bVar6 = *(int *)((longlong)param_3 + 0x18) <= *(int *)(puVar5 + 3);
      }
      if (bVar6 == false) {
        puVar4 = (undefined8 *)puVar5[2];
      }
      else {
        puVar4 = (undefined8 *)*puVar5;
      }
    } while (*(char *)((longlong)puVar4 + 0x21) == '\0');
  }
  puVar4 = puVar5;
  if (bVar6 != false) {
    if (puVar5 == (undefined8 *)**(undefined8 **)(param_1 + 8)) {
      bVar6 = true;
      goto LAB_14063f276;
    }
    if (*(char *)((longlong)puVar5 + 0x21) == '\0') {
      puVar4 = (undefined8 *)*puVar5;
      if (*(char *)((longlong)puVar4 + 0x21) == '\0') {
        cVar1 = *(char *)((longlong)puVar4[2] + 0x21);
        puVar3 = (undefined8 *)puVar4[2];
        while (cVar1 == '\0') {
          cVar1 = *(char *)((longlong)puVar3[2] + 0x21);
          puVar4 = puVar3;
          puVar3 = (undefined8 *)puVar3[2];
        }
      }
      else {
        cVar1 = *(char *)((longlong)puVar5[1] + 0x21);
        puVar3 = (undefined8 *)puVar5[1];
        puVar4 = puVar5;
        while ((puVar2 = puVar3, cVar1 == '\0' && (puVar4 == (undefined8 *)*puVar2))) {
          cVar1 = *(char *)((longlong)puVar2[1] + 0x21);
          puVar3 = (undefined8 *)puVar2[1];
          puVar4 = puVar2;
        }
        if (*(char *)((longlong)puVar4 + 0x21) == '\0') {
          puVar4 = puVar2;
        }
      }
    }
    else {
      puVar4 = (undefined8 *)puVar5[2];
    }
  }
  if (*(int *)((longlong)param_3 + 0x18) <= *(int *)(puVar4 + 3)) {
    operator_delete(param_3);
    *param_2 = puVar4;
    *(undefined1 *)(param_2 + 1) = 0;
    return param_2;
  }
LAB_14063f276:
  puVar5 = (undefined8 *)FUN_14063edf0(param_1,local_res8,bVar6,puVar5,param_3);
  *(undefined1 *)(param_2 + 1) = 1;
  *param_2 = *puVar5;
  return param_2;
}

