
undefined8 FUN_1800128c0(undefined8 param_1,ushort *param_2,ushort *param_3)

{
  bool bVar1;
  
  bVar1 = *param_2 < *param_3;
  if (*param_2 == *param_3) {
    bVar1 = (byte)param_2[1] < (byte)param_3[1];
    if ((byte)param_2[1] == (byte)param_3[1]) {
      bVar1 = *(byte *)((longlong)param_2 + 3) < *(byte *)((longlong)param_3 + 3);
      if (*(byte *)((longlong)param_2 + 3) == *(byte *)((longlong)param_3 + 3)) {
        bVar1 = (byte)param_2[2] < (byte)param_3[2];
        if ((byte)param_2[2] == (byte)param_3[2]) {
          bVar1 = *(byte *)((longlong)param_2 + 5) < *(byte *)((longlong)param_3 + 5);
          if (*(byte *)((longlong)param_2 + 5) == *(byte *)((longlong)param_3 + 5)) {
            bVar1 = (byte)param_2[3] < (byte)param_3[3];
            if ((byte)param_2[3] == (byte)param_3[3]) {
              return 0;
            }
          }
        }
      }
    }
  }
  if (!bVar1) {
    return 1;
  }
  return 0xffffffff;
}

