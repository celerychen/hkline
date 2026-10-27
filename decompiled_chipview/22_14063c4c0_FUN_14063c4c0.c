
void FUN_14063c4c0(undefined8 *param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  undefined8 *puVar1;
  longlong *plVar2;
  undefined8 uVar3;
  
  uVar3 = 0xfffffffffffffffe;
  *param_1 = UBaseInner::vftable;
  FUN_14063c250();
  puVar1 = (undefined8 *)param_1[0x50];
  if (puVar1 != (undefined8 *)0x0) {
    (**(code **)*puVar1)(puVar1,1,param_3,param_4,uVar3);
    param_1[0x50] = 0;
  }
  if ((longlong *)param_1[0x49] != (longlong *)0x0) {
    (**(code **)(*(longlong *)param_1[0x49] + 0xd0))();
  }
  plVar2 = (longlong *)param_1[0x49];
  if (plVar2 != (longlong *)0x0) {
    (**(code **)(*plVar2 + 8))(plVar2,1);
    param_1[0x49] = 0;
  }
  FUN_140636000(param_1);
  return;
}

