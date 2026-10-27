
void * FUN_14063e800(undefined8 param_1,ulonglong param_2)

{
  void *pvVar1;
  char *local_res10 [3];
  undefined **local_28 [5];
  
  if (param_2 == 0) {
    return (void *)0x0;
  }
  if ((param_2 < 0x666666666666667) &&
     (pvVar1 = operator_new(param_2 * 0x28), pvVar1 != (void *)0x0)) {
    return pvVar1;
  }
  local_res10[0] = (char *)0x0;
  std::exception::exception((exception *)local_28,local_res10);
  local_28[0] = std::bad_alloc::vftable;
                    /* WARNING: Subroutine does not return */
  _CxxThrowException(local_28,(ThrowInfo *)&DAT_140bc5930);
}

