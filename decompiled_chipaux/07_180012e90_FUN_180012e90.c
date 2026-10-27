
undefined4 FUN_180012e90(undefined8 param_1,short param_2)

{
  short sVar1;
  
  if (((param_2 == 0) || (param_2 == 1)) || (param_2 == 2)) {
    sVar1 = FUN_180012920();
    if (((((sVar1 == 2) || (sVar1 == 3)) || ((sVar1 == 4 || ((sVar1 == 5 || (sVar1 == 0xd)))))) ||
        (sVar1 == 0xe)) ||
       ((((sVar1 == 0xf || (sVar1 == 0x10)) || (sVar1 == 0x17)) || (sVar1 == 0x16)))) {
      return DAT_1800eb7f8;
    }
  }
  else if (((param_2 == 0x47) || (param_2 == 0x1f)) || ((param_2 == 0x20 || (param_2 == 0x31)))) {
    return DAT_1800eb804;
  }
  return DAT_1800eb734;
}

