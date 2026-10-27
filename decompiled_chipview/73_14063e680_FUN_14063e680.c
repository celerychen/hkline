
void * FUN_14063e680(ulonglong param_1)

{
  void *pvVar1;
  char *local_res8 [4];
  undefined **local_28 [5];
  
  if (param_1 == 0) {
    return (void *)0x0;
  }
  if ((param_1 < 0x666666666666667) &&
     (pvVar1 = operator_new(param_1 * 0x28), pvVar1 != (void *)0x0)) {
    return pvVar1;
  }
  local_res8[0] = (char *)0x0;
  std::exception::exception((exception *)local_28,local_res8);
  local_28[0] = std::bad_alloc::vftable;
                    /* WARNING: Subroutine does not return */
  _CxxThrowException(local_28,(ThrowInfo *)&DAT_140bc5930);
}

