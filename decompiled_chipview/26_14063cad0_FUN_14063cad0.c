
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined8 * FUN_14063cad0(undefined8 *param_1,longlong param_2,char *param_3)

{
  char cVar1;
  int iVar2;
  BOOL BVar3;
  char *pcVar4;
  undefined8 uVar5;
  longlong *plVar6;
  longlong *plVar7;
  longlong lVar8;
  undefined1 auStack_98 [32];
  void **local_78;
  undefined8 local_70;
  undefined4 local_68;
  undefined8 local_60;
  void *local_58;
  undefined8 *local_50;
  undefined8 local_48;
  void *local_40;
  undefined8 local_38;
  ulonglong local_30;
  
  local_48 = 0xfffffffffffffffe;
  local_30 = DAT_140c095f0 ^ (ulonglong)auStack_98;
  local_50 = param_1;
  FUN_140636180();
  *param_1 = UBaseInner::vftable;
  plVar7 = (longlong *)0x0;
  param_1[0x52] = 0;
  pcVar4 = (char *)FUN_140237000(*(undefined4 *)(param_2 + 0x42),*(undefined4 *)(param_2 + 0x46));
  strncpy((char *)(param_1 + 0x53),pcVar4,0x26);
  *(undefined1 *)((longlong)param_1 + 0x2be) = 0;
  lVar8 = DAT_1410f6328 - DAT_1410f6320 >> 0x3f;
  if ((DAT_1410f6328 - DAT_1410f6320) / 0x369 + lVar8 != lVar8) {
    lVar8 = -1;
    pcVar4 = &DAT_1410f3900;
    do {
      if (lVar8 == 0) break;
      lVar8 = lVar8 + -1;
      cVar1 = *pcVar4;
      pcVar4 = pcVar4 + 1;
    } while (cVar1 != '\0');
    if ((lVar8 != -2) &&
       (((iVar2 = *(int *)(param_2 + 0x42), iVar2 == 0x42 || (iVar2 == 0x43)) || (iVar2 == 0x46))))
    {
      strncpy((char *)(param_1 + 0x53),&DAT_1410f3900,0x26);
      *(undefined1 *)((longlong)param_1 + 0x2be) = 0;
    }
  }
  pcVar4 = param_3;
  do {
    cVar1 = *pcVar4;
    pcVar4[(longlong)param_1 + (0x250 - (longlong)param_3)] = cVar1;
    pcVar4 = pcVar4 + 1;
  } while (cVar1 != '\0');
  uVar5 = FUN_14051f5a0(&DAT_1410f5258,param_1 + 0x4a);
  param_1[0x51] = uVar5;
  param_1[0x50] = 0;
  plVar6 = plVar7;
  switch(*(undefined4 *)(param_2 + 0x42)) {
  case 0x18:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_14065b710(local_58,param_2);
    }
    break;
  case 0x19:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_14078e9b0(local_58,param_2);
    }
    break;
  case 0x1a:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_1407548e0(local_58,param_2);
    }
    break;
  case 0x1b:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_140791ab0(local_58,param_2);
    }
    param_1[0x50] = plVar6;
    uVar5 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
            CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                      ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)&local_40,
                       "3");
    (**(code **)(*(longlong *)param_1[0x50] + 0x80))((longlong *)param_1[0x50],uVar5);
    goto LAB_14063cedb;
  case 0x1c:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_140748780(local_58,param_2);
    }
    break;
  default:
    local_58 = operator_new(0x88);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_14063bcc0(local_58,param_2,param_1 + 0x4a);
    }
    break;
  case 0x3b:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_140659080(local_58,param_2);
    }
    break;
  case 0x3d:
  case 0x40:
  case 0x42:
  case 0x43:
  case 0x4b:
  case 0x4c:
  case 0x4d:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_14082f9c0(local_58,param_2);
    }
    break;
  case 0x3e:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_14063d6c0(local_58,param_2);
    }
    break;
  case 0x45:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_140791ab0(local_58,param_2);
    }
    break;
  case 0x46:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_140641720(local_58,param_2);
    }
    break;
  case 0x47:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_140790e20(local_58,param_2);
    }
    break;
  case 0x48:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_14082d4b0(local_58,param_2);
    }
    break;
  case 0x49:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_140781430(local_58,param_2);
    }
    break;
  case 0x4a:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_1407688d0(local_58,param_2);
    }
    break;
  case 0x65:
    local_58 = operator_new(0x90);
    if (local_58 != (void *)0x0) {
      plVar6 = (longlong *)FUN_1407b9350(local_58,param_2);
    }
  }
  param_1[0x50] = plVar6;
LAB_14063cedb:
  param_1[0x49] = 0;
  local_40 = operator_new(0xe0);
  if (local_40 != (void *)0x0) {
    plVar7 = (longlong *)FUN_140886970(local_40,param_1,0);
  }
  param_1[0x49] = plVar7;
  local_40 = (void *)0x0;
  local_38 = 0;
  local_60 = 0;
  local_68 = 0x839e;
  local_70 = param_1[3];
  local_78 = &local_40;
  (**(code **)(*plVar7 + 0xb8))(plVar7,"CFQS_Vessel",&DAT_140a94146,0x50000000);
  BVar3 = IsWindow(*(HWND *)(param_1[0x49] + 0x40));
  if (BVar3 != 0) {
    FUN_14063c550(param_1);
  }
  return param_1;
}

