
void FUN_14063e900(longlong param_1)

{
  undefined8 uVar1;
  undefined8 *puVar2;
  char *local_res10 [3];
  undefined **local_28 [4];
  
  puVar2 = operator_new(0x28);
  if (puVar2 != (undefined8 *)0x0) {
    *puVar2 = *(undefined8 *)(param_1 + 8);
    puVar2[1] = *(undefined8 *)(param_1 + 8);
    uVar1 = *(undefined8 *)(param_1 + 8);
    *(undefined2 *)(puVar2 + 4) = 0;
    puVar2[2] = uVar1;
    return;
  }
  local_res10[0] = (char *)0x0;
  std::exception::exception((exception *)local_28,local_res10);
  local_28[0] = std::bad_alloc::vftable;
                    /* WARNING: Subroutine does not return */
  _CxxThrowException(local_28,(ThrowInfo *)&DAT_140bc5930);
}

