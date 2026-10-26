
undefined8 FUN_18007a0e0(longlong param_1)

{
  int iVar1;
  
  if (param_1 == 0) {
    return 0;
  }
  iVar1 = FUN_180079910(param_1,"HORCALC",0);
  if (((iVar1 == 0) && (iVar1 = FUN_180079910(param_1,"INSORT",0), iVar1 == 0)) &&
     (iVar1 = FUN_180079910(param_1,"INSUM",0), iVar1 == 0)) {
    return 0;
  }
  return 1;
}

