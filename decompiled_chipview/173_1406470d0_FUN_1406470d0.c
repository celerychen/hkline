
undefined8 FUN_1406470d0(longlong param_1)

{
  double dVar1;
  
  if (((param_1 != 0) &&
      (DAT_140987428 < *(float *)(param_1 + 4) || DAT_140987428 == *(float *)(param_1 + 4))) &&
     (DAT_140987428 <= *(float *)(param_1 + 0x14))) {
    dVar1 = (double)*(float *)(param_1 + 4);
    return CONCAT44((int)((ulonglong)dVar1 >> 0x20),
                    (float)(((double)(*(float *)(param_1 + 0x14) - *(float *)(param_1 + 4)) *
                            DAT_140984ab0) / dVar1));
  }
  return 0;
}

