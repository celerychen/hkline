
undefined8 * FUN_14063f4b0(longlong param_1,undefined8 *param_2,longlong *param_3,longlong param_4)

{
  char cVar1;
  int iVar2;
  int iVar3;
  longlong *plVar4;
  int iVar5;
  longlong *plVar6;
  longlong *plVar7;
  undefined8 *puVar8;
  longlong *plVar9;
  longlong *plVar10;
  undefined1 local_18 [16];
  
  if (*(longlong *)(param_1 + 0x10) == 0) {
    FUN_14063edf0(param_1,param_2,1,*(undefined8 *)(param_1 + 8),param_4);
    return param_2;
  }
  plVar4 = *(longlong **)(param_1 + 8);
  if (param_3 == (longlong *)*plVar4) {
    if (*(int *)(param_4 + 0x18) < (int)param_3[3]) {
      FUN_14063edf0(param_1,param_2,1,param_3,param_4);
      return param_2;
    }
  }
  else {
    if (param_3 == plVar4) {
      if (*(int *)(plVar4[2] + 0x18) < *(int *)(param_4 + 0x18)) {
        FUN_14063edf0(param_1,param_2,0,plVar4[2],param_4);
        return param_2;
      }
      goto LAB_14063f69b;
    }
    iVar2 = *(int *)(param_4 + 0x18);
    iVar3 = (int)param_3[3];
    iVar5 = iVar3 - iVar2;
    plVar10 = param_3;
    if (iVar2 < iVar3) {
      if (*(char *)((longlong)param_3 + 0x21) == '\0') {
        plVar9 = (longlong *)*param_3;
        if (*(char *)((longlong)plVar9 + 0x21) == '\0') {
          cVar1 = *(char *)(plVar9[2] + 0x21);
          plVar7 = (longlong *)plVar9[2];
          while (cVar1 == '\0') {
            cVar1 = *(char *)(plVar7[2] + 0x21);
            plVar9 = plVar7;
            plVar7 = (longlong *)plVar7[2];
          }
        }
        else {
          cVar1 = *(char *)(param_3[1] + 0x21);
          plVar7 = (longlong *)param_3[1];
          plVar9 = param_3;
          while ((plVar6 = plVar7, cVar1 == '\0' && (plVar9 == (longlong *)*plVar6))) {
            cVar1 = *(char *)(plVar6[1] + 0x21);
            plVar7 = (longlong *)plVar6[1];
            plVar9 = plVar6;
          }
          if (*(char *)((longlong)plVar9 + 0x21) == '\0') {
            plVar9 = plVar6;
          }
        }
      }
      else {
        plVar9 = (longlong *)param_3[2];
      }
      if ((int)plVar9[3] < iVar2) {
        cVar1 = *(char *)(plVar9[2] + 0x21);
        goto joined_r0x00014063f5e6;
      }
      iVar3 = (int)param_3[3];
      iVar5 = iVar3 - iVar2;
    }
    if (SBORROW4(iVar3,iVar2) != iVar5 < 0) {
      if (*(char *)((longlong)param_3 + 0x21) == '\0') {
        plVar10 = (longlong *)param_3[2];
        if (*(char *)((longlong)plVar10 + 0x21) == '\0') {
          cVar1 = *(char *)(*plVar10 + 0x21);
          plVar9 = (longlong *)*plVar10;
          while (cVar1 == '\0') {
            cVar1 = *(char *)(*plVar9 + 0x21);
            plVar10 = plVar9;
            plVar9 = (longlong *)*plVar9;
          }
        }
        else {
          cVar1 = *(char *)(param_3[1] + 0x21);
          plVar7 = (longlong *)param_3[1];
          plVar9 = param_3;
          while ((plVar10 = plVar7, cVar1 == '\0' && (plVar9 == (longlong *)plVar10[2]))) {
            cVar1 = *(char *)(plVar10[1] + 0x21);
            plVar7 = (longlong *)plVar10[1];
            plVar9 = plVar10;
          }
        }
      }
      if ((plVar10 == plVar4) || (iVar2 < (int)plVar10[3])) {
        cVar1 = *(char *)(param_3[2] + 0x21);
        plVar9 = param_3;
joined_r0x00014063f5e6:
        if (cVar1 == '\0') {
          FUN_14063edf0(param_1,param_2,1,plVar10,param_4);
          return param_2;
        }
        FUN_14063edf0(param_1,param_2,0,plVar9,param_4);
        return param_2;
      }
    }
  }
LAB_14063f69b:
  puVar8 = (undefined8 *)FUN_14063f200(param_1,local_18,param_4,0);
  *param_2 = *puVar8;
  return param_2;
}

