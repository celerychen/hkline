
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_1406412e0(longlong param_1)

{
  char cVar1;
  long lVar2;
  char *pcVar3;
  longlong lVar4;
  undefined1 auStack_68 [32];
  int local_48;
  undefined4 local_40;
  undefined4 local_38;
  undefined4 local_30;
  tagRECT local_28;
  ulonglong local_18;
  
  local_18 = DAT_140c095f0 ^ (ulonglong)auStack_68;
  if (*(longlong *)(param_1 + 0x18) != 0) {
    local_28.left = 0;
    local_28.top = 0;
    local_28.right = 0;
    local_28.bottom = 0;
    GetClientRect(*(HWND *)(*(longlong *)(param_1 + 0x18) + 0x40),&local_28);
    local_28.bottom = local_28.bottom + -1;
    if (*(int *)(param_1 + 0xa4) == 0) {
      if (*(int *)(param_1 + 0xa0) == 0) {
        if (DAT_141152bd8 != (code *)0x0) {
          pcVar3 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                             ((CSimpleStringT<char,1> *)(param_1 + 0x20));
          lVar4 = -1;
          do {
            if (lVar4 == 0) break;
            lVar4 = lVar4 + -1;
            cVar1 = *pcVar3;
            pcVar3 = pcVar3 + 1;
          } while (cVar1 != '\0');
          if (lVar4 != -2) {
            pcVar3 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                               ((CSimpleStringT<char,1> *)(param_1 + 0x20));
            lVar2 = atol(pcVar3);
            if (-1 < lVar2) {
              local_48 = (*(int *)(param_1 + 0x7a) * 10000 + *(int *)(param_1 + 0x30)) * 10000 +
                         *(int *)(param_1 + 0x82);
              local_40 = 0;
              (*DAT_141152bd8)(lVar2,*(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x40),0xb33,
                               *(int *)(param_1 + 0x86) * 10000 + *(int *)(param_1 + 0x66));
              *(undefined4 *)(param_1 + 0xa0) = 1;
            }
          }
        }
        if (*(int *)(param_1 + 0xa0) == 0) {
          pcVar3 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                             ((CSimpleStringT<char,1> *)(param_1 + 0x20));
          lVar4 = -1;
          do {
            if (lVar4 == 0) break;
            lVar4 = lVar4 + -1;
            cVar1 = *pcVar3;
            pcVar3 = pcVar3 + 1;
          } while (cVar1 != '\0');
          if (lVar4 == -2) {
            return;
          }
          if (DAT_141152bd8 != (code *)0x0) {
            return;
          }
          local_30 = 0;
          local_38 = 0;
          local_40 = 0;
          local_48 = 5;
          FUN_140216c60(3,&DAT_140a94146,&DAT_140a557f8,&DAT_140a94146);
          return;
        }
      }
      (*DAT_141152be0)(*(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x40),5,0);
    }
    else if (local_28.right - local_28.left < 1) {
      FUN_140641000(param_1,1);
      *(undefined4 *)(param_1 + 0xa0) = 0;
    }
    else {
      FUN_140641000(param_1,0);
      *(undefined4 *)(param_1 + 0xa0) = 1;
    }
  }
  return;
}

