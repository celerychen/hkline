
void FUN_14063dc70(longlong param_1,int param_2)

{
  undefined4 uVar1;
  
  *(int *)(param_1 + 0x2a4) = param_2;
  uVar1 = FUN_1401bb7c0(param_1 + 0x2b8,*(undefined4 *)(param_1 + 0x2a8),param_1 + 0x60,0 < param_2)
  ;
  *(undefined4 *)(param_1 + 0x2ac) = uVar1;
  return;
}

