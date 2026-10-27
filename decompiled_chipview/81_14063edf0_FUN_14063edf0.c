
undefined8 *
FUN_14063edf0(longlong param_1,undefined8 *param_2,char param_3,undefined8 *param_4,
             longlong *param_5)

{
  char cVar1;
  longlong *plVar2;
  code *pcVar3;
  undefined8 *puVar4;
  longlong lVar5;
  longlong *plVar6;
  longlong *plVar7;
  longlong *plVar8;
  
  if (0x1ffffffffffffffd < *(ulonglong *)(param_1 + 0x10)) {
    operator_delete(param_5);
    std::_Xlength_error("map/set<T> too long");
    pcVar3 = (code *)swi(3);
    puVar4 = (undefined8 *)(*pcVar3)();
    return puVar4;
  }
  *(ulonglong *)(param_1 + 0x10) = *(ulonglong *)(param_1 + 0x10) + 1;
  param_5[1] = (longlong)param_4;
  if (param_4 == *(undefined8 **)(param_1 + 8)) {
    (*(undefined8 **)(param_1 + 8))[1] = param_5;
    **(undefined8 **)(param_1 + 8) = param_5;
    lVar5 = *(longlong *)(param_1 + 8);
  }
  else {
    if (param_3 != '\0') {
      *param_4 = param_5;
      if (param_4 == (undefined8 *)**(longlong **)(param_1 + 8)) {
        **(longlong **)(param_1 + 8) = (longlong)param_5;
      }
      goto LAB_14063ee79;
    }
    param_4[2] = param_5;
    lVar5 = *(longlong *)(param_1 + 8);
    if (param_4 != *(undefined8 **)(lVar5 + 0x10)) goto LAB_14063ee79;
  }
  *(longlong **)(lVar5 + 0x10) = param_5;
LAB_14063ee79:
  cVar1 = *(char *)(param_5[1] + 0x20);
  plVar7 = param_5;
  do {
    if (cVar1 != '\0') {
      lVar5 = *(longlong *)(param_1 + 8);
      *param_2 = param_5;
      *(undefined1 *)(*(longlong *)(lVar5 + 8) + 0x20) = 1;
      return param_2;
    }
    plVar6 = (longlong *)plVar7[1];
    plVar8 = (longlong *)plVar6[1];
    if (plVar6 == (longlong *)*plVar8) {
      lVar5 = plVar8[2];
      if (*(char *)(lVar5 + 0x20) != '\0') {
        if (plVar7 == (longlong *)plVar6[2]) {
          plVar7 = (longlong *)plVar6[2];
          plVar6[2] = *plVar7;
          if (*(char *)(*plVar7 + 0x21) == '\0') {
            *(longlong **)(*plVar7 + 8) = plVar6;
          }
          plVar7[1] = plVar6[1];
          if (plVar6 == *(longlong **)(*(longlong *)(param_1 + 8) + 8)) {
            *(longlong **)(*(longlong *)(param_1 + 8) + 8) = plVar7;
          }
          else {
            plVar8 = (longlong *)plVar6[1];
            if (plVar6 == (longlong *)*plVar8) {
              *plVar8 = (longlong)plVar7;
            }
            else {
              plVar8[2] = (longlong)plVar7;
            }
          }
          *plVar7 = (longlong)plVar6;
          plVar6[1] = (longlong)plVar7;
          plVar7 = plVar6;
        }
        *(undefined1 *)(plVar7[1] + 0x20) = 1;
        *(undefined1 *)(*(longlong *)(plVar7[1] + 8) + 0x20) = 0;
        plVar6 = *(longlong **)(plVar7[1] + 8);
        plVar8 = (longlong *)*plVar6;
        *plVar6 = plVar8[2];
        if (*(char *)(plVar8[2] + 0x21) == '\0') {
          *(longlong **)(plVar8[2] + 8) = plVar6;
        }
        plVar8[1] = plVar6[1];
        if (plVar6 == *(longlong **)(*(longlong *)(param_1 + 8) + 8)) {
          *(longlong **)(*(longlong *)(param_1 + 8) + 8) = plVar8;
          plVar8[2] = (longlong)plVar6;
        }
        else {
          plVar2 = (longlong *)plVar6[1];
          if (plVar6 == (longlong *)plVar2[2]) {
            plVar2[2] = (longlong)plVar8;
            plVar8[2] = (longlong)plVar6;
          }
          else {
            *plVar2 = (longlong)plVar8;
            plVar8[2] = (longlong)plVar6;
          }
        }
        goto LAB_14063f058;
      }
LAB_14063ef82:
      *(undefined1 *)(plVar6 + 4) = 1;
      *(undefined1 *)(lVar5 + 0x20) = 1;
      *(undefined1 *)(*(longlong *)(plVar7[1] + 8) + 0x20) = 0;
      plVar7 = *(longlong **)(plVar7[1] + 8);
    }
    else {
      lVar5 = *plVar8;
      if (*(char *)(lVar5 + 0x20) == '\0') goto LAB_14063ef82;
      if (plVar7 == (longlong *)*plVar6) {
        lVar5 = *plVar6;
        *plVar6 = *(longlong *)(lVar5 + 0x10);
        if (*(char *)(*(longlong *)(lVar5 + 0x10) + 0x21) == '\0') {
          *(longlong **)(*(longlong *)(lVar5 + 0x10) + 8) = plVar6;
        }
        *(longlong *)(lVar5 + 8) = plVar6[1];
        if (plVar6 == *(longlong **)(*(longlong *)(param_1 + 8) + 8)) {
          *(longlong *)(*(longlong *)(param_1 + 8) + 8) = lVar5;
        }
        else {
          plVar7 = (longlong *)plVar6[1];
          if (plVar6 == (longlong *)plVar7[2]) {
            plVar7[2] = lVar5;
          }
          else {
            *plVar7 = lVar5;
          }
        }
        *(longlong **)(lVar5 + 0x10) = plVar6;
        plVar6[1] = lVar5;
        plVar7 = plVar6;
      }
      *(undefined1 *)(plVar7[1] + 0x20) = 1;
      *(undefined1 *)(*(longlong *)(plVar7[1] + 8) + 0x20) = 0;
      plVar6 = *(longlong **)(plVar7[1] + 8);
      plVar8 = (longlong *)plVar6[2];
      plVar6[2] = *plVar8;
      if (*(char *)(*plVar8 + 0x21) == '\0') {
        *(longlong **)(*plVar8 + 8) = plVar6;
      }
      plVar8[1] = plVar6[1];
      if (plVar6 == *(longlong **)(*(longlong *)(param_1 + 8) + 8)) {
        *(longlong **)(*(longlong *)(param_1 + 8) + 8) = plVar8;
      }
      else {
        puVar4 = (undefined8 *)plVar6[1];
        if (plVar6 == (longlong *)*puVar4) {
          *puVar4 = plVar8;
        }
        else {
          puVar4[2] = plVar8;
        }
      }
      *plVar8 = (longlong)plVar6;
LAB_14063f058:
      plVar6[1] = (longlong)plVar8;
    }
    cVar1 = *(char *)(plVar7[1] + 0x20);
  } while( true );
}

