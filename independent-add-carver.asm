Microsoft (R) COFF/PE Dumper Version 14.44.35229.0
Copyright (C) Microsoft Corporation.  All rights reserved.


Dump of file E:\steam\steamapps\common\Kenshi\RE_Kenshi\kenshi_x64.exe

File Type: EXECUTABLE IMAGE

  0000000140DD8FB0: 48 89 5C 24 08     mov         qword ptr [rsp+8],rbx
  0000000140DD8FB5: 48 89 6C 24 10     mov         qword ptr [rsp+10h],rbp
  0000000140DD8FBA: 48 89 74 24 18     mov         qword ptr [rsp+18h],rsi
  0000000140DD8FBF: 57                 push        rdi
  0000000140DD8FC0: 48 83 EC 20        sub         rsp,20h
  0000000140DD8FC4: 48 8B E9           mov         rbp,rcx
  0000000140DD8FC7: 8B 0D FB D9 35 01  mov         ecx,dword ptr [00000001421369C8h]
  0000000140DD8FCD: 41 0F B6 F8        movzx       edi,r8b
  0000000140DD8FD1: 48 8B DA           mov         rbx,rdx
  0000000140DD8FD4: FF 15 6E AA 46 01  call        qword ptr [0000000142243A48h]
  0000000140DD8FDA: BA 20 00 00 00     mov         edx,20h
  0000000140DD8FDF: 48 8B 48 58        mov         rcx,qword ptr [rax+58h]
  0000000140DD8FE3: 48 8B 01           mov         rax,qword ptr [rcx]
  0000000140DD8FE6: FF 50 08           call        qword ptr [rax+8]
  0000000140DD8FE9: 48 85 C0           test        rax,rax
  0000000140DD8FEC: 74 10              je          0000000140DD8FFE
  0000000140DD8FEE: 48 8B D3           mov         rdx,rbx
  0000000140DD8FF1: 48 8B C8           mov         rcx,rax
  0000000140DD8FF4: E8 57 18 FB FF     call        0000000140D8A850
  0000000140DD8FF9: 48 8B D8           mov         rbx,rax
  0000000140DD8FFC: EB 02              jmp         0000000140DD9000
  0000000140DD8FFE: 33 DB              xor         ebx,ebx
  0000000140DD9000: 40 0F B6 D7        movzx       edx,dil
  0000000140DD9004: 48 8B CB           mov         rcx,rbx
  0000000140DD9007: E8 24 18 FB FF     call        0000000140D8A830
  0000000140DD900C: 8B 85 FC 00 00 00  mov         eax,dword ptr [rbp+00000000000000FCh]
  0000000140DD9012: 25 FF FF FF 3F     and         eax,3FFFFFFFh
  0000000140DD9017: 39 85 F8 00 00 00  cmp         dword ptr [rbp+00000000000000F8h],eax
  0000000140DD901D: 75 19              jne         0000000140DD9038
  0000000140DD901F: 48 8D 95 F0 00 00  lea         rdx,[rbp+00000000000000F0h]
                    00
  0000000140DD9026: 48 8D 0D AB B4 32  lea         rcx,[00000001421044D8h]
                    01
  0000000140DD902D: 41 B8 08 00 00 00  mov         r8d,8
  0000000140DD9033: E8 68 AA DC FF     call        0000000140BA3AA0
  0000000140DD9038: 48 63 8D F8 00 00  movsxd      rcx,dword ptr [rbp+00000000000000F8h]
                    00
  0000000140DD903F: 48 8B 85 F0 00 00  mov         rax,qword ptr [rbp+00000000000000F0h]
                    00
  0000000140DD9046: 48 8D 14 C8        lea         rdx,[rax+rcx*8]
  0000000140DD904A: 48 85 D2           test        rdx,rdx
  0000000140DD904D: 74 07              je          0000000140DD9056
  0000000140DD904F: 48 C7 02 00 00 00  mov         qword ptr [rdx],0
                    00
  0000000140DD9056: 48 63 85 F8 00 00  movsxd      rax,dword ptr [rbp+00000000000000F8h]
                    00
  0000000140DD905D: 48 8B B5 F0 00 00  mov         rsi,qword ptr [rbp+00000000000000F0h]
                    00
  0000000140DD9064: 48 8B F8           mov         rdi,rax
  0000000140DD9067: FF C0              inc         eax
  0000000140DD9069: 89 85 F8 00 00 00  mov         dword ptr [rbp+00000000000000F8h],eax
  0000000140DD906F: 48 8B 14 FE        mov         rdx,qword ptr [rsi+rdi*8]
  0000000140DD9073: 48 85 D2           test        rdx,rdx
  0000000140DD9076: 74 3E              je          0000000140DD90B6
  0000000140DD9078: 48 3B D3           cmp         rdx,rbx
  0000000140DD907B: 74 39              je          0000000140DD90B6
  0000000140DD907D: 66 83 7A 0A 00     cmp         word ptr [rdx+0Ah],0
  0000000140DD9082: 74 32              je          0000000140DD90B6
  0000000140DD9084: 0F 0D 4A 08        prefetchw   [rdx+8]
  0000000140DD9088: 0F 1F 84 00 00 00  nop         dword ptr [rax+rax+0000000000000000h]
                    00 00
  0000000140DD9090: 8B 42 08           mov         eax,dword ptr [rdx+8]
  0000000140DD9093: 8D 48 FF           lea         ecx,[rax-1]
  0000000140DD9096: 33 C8              xor         ecx,eax
  0000000140DD9098: 44 0F B7 C1        movzx       r8d,cx
  0000000140DD909C: 44 33 C0           xor         r8d,eax
  0000000140DD909F: F0 44 0F B1 42 08  lock cmpxchg dword ptr [rdx+8],r8d
  0000000140DD90A5: 75 E9              jne         0000000140DD9090
  0000000140DD90A7: 66 45 85 C0        test        r8w,r8w
  0000000140DD90AB: 75 09              jne         0000000140DD90B6
  0000000140DD90AD: 48 8B 02           mov         rax,qword ptr [rdx]
  0000000140DD90B0: 48 8B CA           mov         rcx,rdx
  0000000140DD90B3: FF 50 18           call        qword ptr [rax+18h]
  0000000140DD90B6: 48 8B 6C 24 38     mov         rbp,qword ptr [rsp+38h]
  0000000140DD90BB: 48 89 1C FE        mov         qword ptr [rsi+rdi*8],rbx
  0000000140DD90BF: 48 8B 5C 24 30     mov         rbx,qword ptr [rsp+30h]
  0000000140DD90C4: 48 8B 74 24 40     mov         rsi,qword ptr [rsp+40h]
  0000000140DD90C9: 48 83 C4 20        add         rsp,20h
  0000000140DD90CD: 5F                 pop         rdi
  0000000140DD90CE: C3                 ret
  0000000140DD90CF: CC                 int         3
  0000000140DD90D0: CC                 int         3
  0000000140DD90D1: CC                 int         3
  0000000140DD90D2: CC                 int         3
  0000000140DD90D3: CC                 int         3
  0000000140DD90D4: CC                 int         3
  0000000140DD90D5: CC                 int         3
  0000000140DD90D6: CC                 int         3
  0000000140DD90D7: CC                 int         3
  0000000140DD90D8: CC                 int         3
  0000000140DD90D9: CC                 int         3
  0000000140DD90DA: CC                 int         3
  0000000140DD90DB: CC                 int         3
  0000000140DD90DC: CC                 int         3
  0000000140DD90DD: CC                 int         3
  0000000140DD90DE: CC                 int         3
  0000000140DD90DF: CC                 int         3
  0000000140DD90E0: 48 89 5C 24 08     mov         qword ptr [rsp+8],rbx
  0000000140DD90E5: 48 89 6C 24 10     mov         qword ptr [rsp+10h],rbp
  0000000140DD90EA: 48 89 74 24 18     mov         qword ptr [rsp+18h],rsi
  0000000140DD90EF: 57                 push        rdi
  0000000140DD90F0: 48 83 EC 20        sub         rsp,20h
  0000000140DD90F4: 48 8B F9           mov         rdi,rcx
  0000000140DD90F7: 8B 0D CB D8 35 01  mov         ecx,dword ptr [00000001421369C8h]
  0000000140DD90FD: 49 8B D8           mov         rbx,r8
  0000000140DD9100: 8B F2              mov         esi,edx
  0000000140DD9102: FF 15 40 A9 46 01  call        qword ptr [0000000142243A48h]
  0000000140DD9108: BA 20 00 00 00     mov         edx,20h
  0000000140DD910D: 48 8B 48 58        mov         rcx,qword ptr [rax+58h]
  0000000140DD9111: 48 8B 01           mov         rax,qword ptr [rcx]
  0000000140DD9114: FF 50 08           call        qword ptr [rax+8]
  0000000140DD9117: 48 85 C0           test        rax,rax
  0000000140DD911A: 74 12              je          0000000140DD912E
  0000000140DD911C: 4C 8B C3           mov         r8,rbx
  0000000140DD911F: 8B D6              mov         edx,esi
  0000000140DD9121: 48 8B C8           mov         rcx,rax
  0000000140DD9124: E8 C7 CE F5 FF     call        0000000140D35FF0
  0000000140DD9129: 48 8B D8           mov         rbx,rax
  0000000140DD912C: EB 02              jmp         0000000140DD9130
  0000000140DD912E: 33 DB              xor         ebx,ebx
  0000000140DD9130: 8B 87 0C 01 00 00  mov         eax,dword ptr [rdi+000000000000010Ch]
  0000000140DD9136: 25 FF FF FF 3F     and         eax,3FFFFFFFh
  0000000140DD913B: 39 87 08 01 00 00  cmp         dword ptr [rdi+0000000000000108h],eax
  0000000140DD9141: 75 19              jne         0000000140DD915C
  0000000140DD9143: 48 8D 97 00 01 00  lea         rdx,[rdi+0000000000000100h]
                    00
  0000000140DD914A: 48 8D 0D 87 B3 32  lea         rcx,[00000001421044D8h]
                    01
  0000000140DD9151: 41 B8 08 00 00 00  mov         r8d,8
  0000000140DD9157: E8 44 A9 DC FF     call        0000000140BA3AA0
  0000000140DD915C: 48 63 8F 08 01 00  movsxd      rcx,dword ptr [rdi+0000000000000108h]
                    00
  0000000140DD9163: 48 8B 87 00 01 00  mov         rax,qword ptr [rdi+0000000000000100h]
                    00
  0000000140DD916A: 48 8D 14 C8        lea         rdx,[rax+rcx*8]
  0000000140DD916E: 48 85 D2           test        rdx,rdx
  0000000140DD9171: 74 07              je          0000000140DD917A
  0000000140DD9173: 48 C7 02 00 00 00  mov         qword ptr [rdx],0
                    00
  0000000140DD917A: 48 63 87 08 01 00  movsxd      rax,dword ptr [rdi+0000000000000108h]
                    00
  0000000140DD9181: 48 8B AF 00 01 00  mov         rbp,qword ptr [rdi+0000000000000100h]
                    00
  0000000140DD9188: 48 8B F0           mov         rsi,rax
  0000000140DD918B: FF C0              inc         eax
  0000000140DD918D: 89 87 08 01 00 00  mov         dword ptr [rdi+0000000000000108h],eax
  0000000140DD9193: 48 8B 54 F5 00     mov         rdx,qword ptr [rbp+rsi*8]
  0000000140DD9198: 48 85 D2           test        rdx,rdx
  0000000140DD919B: 74 39              je          0000000140DD91D6
  0000000140DD919D: 48 3B D3           cmp         rdx,rbx
  0000000140DD91A0: 74

  Summary

     1671000 .text
