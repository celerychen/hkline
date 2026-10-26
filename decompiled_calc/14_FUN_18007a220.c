
undefined8 FUN_18007a220(longlong param_1)

{
  int iVar1;
  
  if (param_1 == 0) {
    return 0;
  }
  iVar1 = FUN_180079910(param_1,"ISLASTBUY",1);
  if (((((iVar1 == 0) && (iVar1 = FUN_180079910(param_1,"ISLASTSELL",1), iVar1 == 0)) &&
       (iVar1 = FUN_180079910(param_1,"ISLASTSELLSHORT",1), iVar1 == 0)) &&
      (((iVar1 = FUN_180079910(param_1,"ISLASTBUYSHORT",1), iVar1 == 0 &&
        (iVar1 = FUN_180079910(param_1,"LASTSIGNAL",1), iVar1 == 0)) &&
       ((iVar1 = FUN_180079910(param_1,"BUYPRICE",1), iVar1 == 0 &&
        ((iVar1 = FUN_180079910(param_1,"BUYBARS",1), iVar1 == 0 &&
         (iVar1 = FUN_180079910(param_1,"SELLSHORTPRICE",1), iVar1 == 0)))))))) &&
     ((iVar1 = FUN_180079910(param_1,"SELLSHORTBARS",1), iVar1 == 0 &&
      ((((iVar1 = FUN_180079910(param_1,"SELLPRICE",1), iVar1 == 0 &&
         (iVar1 = FUN_180079910(param_1,"SELLBARS",1), iVar1 == 0)) &&
        (iVar1 = FUN_180079910(param_1,"BUYSHORTPRICE",1), iVar1 == 0)) &&
       (iVar1 = FUN_180079910(param_1,"BUYSHORTBARS",1), iVar1 == 0)))))) {
    return 0;
  }
  return 1;
}

