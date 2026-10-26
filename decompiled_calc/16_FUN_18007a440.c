
undefined8 FUN_18007a440(longlong param_1)

{
  int iVar1;
  
  if (param_1 != 0) {
    iVar1 = FUN_180079910(param_1,"AUTOFILTER",1);
    if (iVar1 != 0) {
      return 1;
    }
  }
  return 0;
}

