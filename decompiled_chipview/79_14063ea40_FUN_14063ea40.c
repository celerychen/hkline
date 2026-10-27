
undefined8 * FUN_14063ea40(longlong param_1,undefined8 *param_2,longlong *param_3)

{
  char cVar1;
  longlong *plVar2;
  longlong lVar3;
  code *pcVar4;
  longlong *plVar5;
  undefined8 *puVar6;
  longlong *plVar7;
  longlong *plVar8;
  longlong *plVar9;
  longlong *plVar10;
  
  if (*(char *)((longlong)param_3 + 0x21) != '\0') {
    std::_Xout_of_range("invalid map/set<T> iterator");
    pcVar4 = (code *)swi(3);
    puVar6 = (undefined8 *)(*pcVar4)();
    return puVar6;
  }
  plVar9 = (longlong *)param_3[2];
  plVar7 = param_3 + 2;
  if (*(char *)((longlong)plVar9 + 0x21) == '\0') {
    cVar1 = *(char *)(*plVar9 + 0x21);
    plVar8 = (longlong *)*plVar9;
    while (cVar1 == '\0') {
      cVar1 = *(char *)(*plVar8 + 0x21);
      plVar9 = plVar8;
      plVar8 = (longlong *)*plVar8;
    }
  }
  else {
    cVar1 = *(char *)(param_3[1] + 0x21);
    plVar10 = (longlong *)param_3[1];
    plVar8 = param_3;
    while ((plVar9 = plVar10, cVar1 == '\0' && (plVar8 == (longlong *)plVar9[2]))) {
      cVar1 = *(char *)(plVar9[1] + 0x21);
      plVar10 = (longlong *)plVar9[1];
      plVar8 = plVar9;
    }
  }
  plVar8 = (longlong *)*param_3;
  if (*(char *)((longlong)plVar8 + 0x21) == '\0') {
    plVar10 = plVar8;
    if ((*(char *)(*plVar7 + 0x21) == '\0') && (plVar10 = (longlong *)plVar9[2], plVar9 != param_3))
    {
      plVar8[1] = (longlong)plVar9;
      *plVar9 = *param_3;
      plVar8 = plVar9;
      if (plVar9 != (longlong *)*plVar7) {
        plVar8 = (longlong *)plVar9[1];
        if (*(char *)((longlong)plVar10 + 0x21) == '\0') {
          plVar10[1] = (longlong)plVar8;
        }
        *plVar8 = (longlong)plVar10;
        plVar9[2] = *plVar7;
        *(longlong **)(*plVar7 + 8) = plVar9;
      }
      if (*(longlong **)(*(longlong *)(param_1 + 8) + 8) == param_3) {
        *(longlong **)(*(longlong *)(param_1 + 8) + 8) = plVar9;
      }
      else {
        puVar6 = (undefined8 *)param_3[1];
        if ((longlong *)*puVar6 == param_3) {
          *puVar6 = plVar9;
        }
        else {
          puVar6[2] = plVar9;
        }
      }
      plVar9[1] = param_3[1];
      lVar3 = plVar9[4];
      *(char *)(plVar9 + 4) = (char)param_3[4];
      *(char *)(param_3 + 4) = (char)lVar3;
      goto LAB_14063ec0f;
    }
  }
  else {
    plVar10 = (longlong *)*plVar7;
  }
  plVar8 = (longlong *)param_3[1];
  if (*(char *)((longlong)plVar10 + 0x21) == '\0') {
    plVar10[1] = (longlong)plVar8;
  }
  if (*(longlong **)(*(longlong *)(param_1 + 8) + 8) == param_3) {
    *(longlong **)(*(longlong *)(param_1 + 8) + 8) = plVar10;
  }
  else if ((longlong *)*plVar8 == param_3) {
    *plVar8 = (longlong)plVar10;
  }
  else {
    plVar8[2] = (longlong)plVar10;
  }
  if ((longlong *)**(undefined8 **)(param_1 + 8) == param_3) {
    plVar7 = plVar8;
    if (*(char *)((longlong)plVar10 + 0x21) == '\0') {
      cVar1 = *(char *)(*plVar10 + 0x21);
      plVar2 = (longlong *)*plVar10;
      plVar7 = plVar10;
      while (plVar5 = plVar2, cVar1 == '\0') {
        plVar2 = (longlong *)*plVar5;
        cVar1 = *(char *)((longlong)plVar2 + 0x21);
        plVar7 = plVar5;
      }
    }
    **(undefined8 **)(param_1 + 8) = plVar7;
  }
  lVar3 = *(longlong *)(param_1 + 8);
  if (*(longlong **)(lVar3 + 0x10) == param_3) {
    if (*(char *)((longlong)plVar10 + 0x21) == '\0') {
      cVar1 = *(char *)(plVar10[2] + 0x21);
      plVar7 = (longlong *)plVar10[2];
      plVar2 = plVar10;
      while (plVar5 = plVar7, cVar1 == '\0') {
        plVar7 = (longlong *)plVar5[2];
        cVar1 = *(char *)((longlong)plVar7 + 0x21);
        plVar2 = plVar5;
      }
      *(longlong **)(lVar3 + 0x10) = plVar2;
    }
    else {
      *(longlong **)(lVar3 + 0x10) = plVar8;
    }
  }
LAB_14063ec0f:
  if ((char)param_3[4] == '\x01') {
    if (plVar10 != *(longlong **)(*(longlong *)(param_1 + 8) + 8)) {
      do {
        plVar7 = plVar8;
        if ((char)plVar10[4] != '\x01') break;
        plVar8 = (longlong *)*plVar7;
        if (plVar10 == plVar8) {
          plVar8 = (longlong *)plVar7[2];
          if ((char)plVar8[4] == '\0') {
            *(undefined1 *)(plVar8 + 4) = 1;
            *(undefined1 *)(plVar7 + 4) = 0;
            FUN_14063e560(param_1,plVar7);
            plVar8 = (longlong *)plVar7[2];
          }
          if (*(char *)((longlong)plVar8 + 0x21) == '\0') {
            if ((*(char *)(*plVar8 + 0x20) != '\x01') || (*(char *)(plVar8[2] + 0x20) != '\x01')) {
              if (*(char *)(plVar8[2] + 0x20) == '\x01') {
                *(undefined1 *)(*plVar8 + 0x20) = 1;
                *(undefined1 *)(plVar8 + 4) = 0;
                FUN_14063e5c0(param_1,plVar8);
                plVar8 = (longlong *)plVar7[2];
              }
              *(char *)(plVar8 + 4) = (char)plVar7[4];
              *(undefined1 *)(plVar7 + 4) = 1;
              *(undefined1 *)(plVar8[2] + 0x20) = 1;
              FUN_14063e560(param_1,plVar7);
              break;
            }
LAB_14063ed00:
            *(undefined1 *)(plVar8 + 4) = 0;
          }
        }
        else {
          if ((char)plVar8[4] == '\0') {
            *(undefined1 *)(plVar8 + 4) = 1;
            *(undefined1 *)(plVar7 + 4) = 0;
            FUN_14063e5c0(param_1,plVar7);
            plVar8 = (longlong *)*plVar7;
          }
          if (*(char *)((longlong)plVar8 + 0x21) == '\0') {
            if ((*(char *)(plVar8[2] + 0x20) == '\x01') && (*(char *)(*plVar8 + 0x20) == '\x01'))
            goto LAB_14063ed00;
            if (*(char *)(*plVar8 + 0x20) == '\x01') {
              *(undefined1 *)(plVar8[2] + 0x20) = 1;
              *(undefined1 *)(plVar8 + 4) = 0;
              FUN_14063e560(param_1,plVar8);
              plVar8 = (longlong *)*plVar7;
            }
            *(char *)(plVar8 + 4) = (char)plVar7[4];
            *(undefined1 *)(plVar7 + 4) = 1;
            *(undefined1 *)(*plVar8 + 0x20) = 1;
            FUN_14063e5c0(param_1,plVar7);
            break;
          }
        }
        plVar8 = (longlong *)plVar7[1];
        plVar10 = plVar7;
      } while (plVar7 != *(longlong **)(*(longlong *)(param_1 + 8) + 8));
    }
    *(undefined1 *)(plVar10 + 4) = 1;
  }
  operator_delete(param_3);
  if (*(longlong *)(param_1 + 0x10) != 0) {
    *(longlong *)(param_1 + 0x10) = *(longlong *)(param_1 + 0x10) + -1;
  }
  *param_2 = plVar9;
  return param_2;
}

