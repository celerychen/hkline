
void FUN_14063c170(longlong param_1,undefined8 *param_2)

{
  undefined8 local_38;
  undefined8 uStack_30;
  undefined4 local_28;
  undefined4 uStack_24;
  undefined4 uStack_20;
  undefined4 uStack_1c;
  undefined8 local_18;
  undefined1 local_10;
  
  if (*(longlong *)(param_1 + 0x280) != 0) {
    local_38 = *param_2;
    uStack_30 = param_2[1];
    local_10 = *(undefined1 *)(param_2 + 5);
    local_28 = *(undefined4 *)(param_2 + 2);
    uStack_24 = *(undefined4 *)((longlong)param_2 + 0x14);
    uStack_20 = *(undefined4 *)(param_2 + 3);
    uStack_1c = *(undefined4 *)((longlong)param_2 + 0x1c);
    local_18 = param_2[4];
    (**(code **)(**(longlong **)(param_1 + 0x280) + 0xa0))
              (*(longlong **)(param_1 + 0x280),&local_38);
  }
  return;
}

