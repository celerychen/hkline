
longlong FUN_1406453f0(longlong param_1,longlong param_2,longlong param_3,undefined8 param_4)

{
  for (; param_1 != param_2; param_1 = param_1 + 8) {
    FUN_1406453d0(param_4,param_3,param_1);
    param_3 = param_3 + 8;
  }
  return param_3;
}

