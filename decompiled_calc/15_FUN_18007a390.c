
undefined8 FUN_18007a390(longlong param_1)

{
  int iVar1;
  
  if (param_1 == 0) {
    return 0;
  }
  iVar1 = FUN_180079910(param_1,"FREEMONEY",1);
  if ((((iVar1 == 0) && (iVar1 = FUN_180079910(param_1,"CURRENTEQUITY",1), iVar1 == 0)) &&
      (iVar1 = FUN_180079910(param_1,"PREVIOUSEQUITY",1), iVar1 == 0)) &&
     (((iVar1 = FUN_180079910(param_1,"PROFITLOSS",1), iVar1 == 0 &&
       (iVar1 = FUN_180079910(param_1,"CLOSEPROFIT",1), iVar1 == 0)) &&
      (iVar1 = FUN_180079910(param_1,"TOTALMARGIN",1), iVar1 == 0)))) {
    return 0;
  }
  return 1;
}

