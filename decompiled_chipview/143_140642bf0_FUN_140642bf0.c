
void FUN_140642bf0(longlong param_1)

{
  int iVar1;
  CSimpleStringT<char,1> *this;
  char *pcVar2;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_res8 [8];
  CFile local_30 [40];
  
  CFile::CFile(local_30);
  this = (CSimpleStringT<char,1> *)FUN_14002f700(local_res8,&DAT_1410f3e18,"cbset.dat");
  pcVar2 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64(this);
  iVar1 = CFile::Open(local_30,pcVar2,0x40,(CFileException *)0x0);
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
  ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_res8);
  if (iVar1 != 0) {
    CFile::Read(local_30,(void *)(param_1 + 0x668),0x3e);
    CFile::Close(local_30);
  }
  if ((*(short *)(param_1 + 0x67e) < 1) || (*(short *)(param_1 + 0x680) < 1)) {
    *(undefined4 *)(param_1 + 0x66c) = 1;
    *(undefined4 *)(param_1 + 0x67e) = 0x60006;
    *(undefined2 *)(param_1 + 0x682) = 10;
    *(undefined2 *)(param_1 + 0x684) = 5;
    *(undefined2 *)(param_1 + 0x686) = 0x14;
    *(undefined2 *)(param_1 + 0x688) = 0x1e;
    *(undefined2 *)(param_1 + 0x68a) = 0x3c;
    *(undefined2 *)(param_1 + 0x68c) = 100;
    *(undefined8 *)(param_1 + 0x68e) = *(undefined8 *)(param_1 + 0x682);
    *(undefined4 *)(param_1 + 0x696) = *(undefined4 *)(param_1 + 0x68a);
    *(undefined4 *)(param_1 + 0x668) = 0x3f800000;
    *(undefined4 *)(param_1 + 0x670) = 1;
  }
  *(int *)(param_1 + 0x560) = (int)*(short *)(param_1 + 0x682);
  *(int *)(param_1 + 0x4b8) = (int)*(short *)(param_1 + 0x68e);
  *(int *)(param_1 + 0x57c) = (int)*(short *)(param_1 + 0x684);
  *(int *)(param_1 + 0x4d4) = (int)*(short *)(param_1 + 0x690);
  *(int *)(param_1 + 0x598) = (int)*(short *)(param_1 + 0x686);
  *(int *)(param_1 + 0x4f0) = (int)*(short *)(param_1 + 0x692);
  *(int *)(param_1 + 0x5b4) = (int)*(short *)(param_1 + 0x688);
  *(int *)(param_1 + 0x50c) = (int)*(short *)(param_1 + 0x694);
  *(int *)(param_1 + 0x5d0) = (int)*(short *)(param_1 + 0x68a);
  *(int *)(param_1 + 0x528) = (int)*(short *)(param_1 + 0x696);
  *(int *)(param_1 + 0x5ec) = (int)*(short *)(param_1 + 0x68c);
  *(int *)(param_1 + 0x544) = (int)*(short *)(param_1 + 0x698);
  FUN_140641c50(param_1);
  CFile::~CFile(local_30);
  return;
}

