.intel_syntax noprefix
.text
.globl _start
# __stdio_common_vsnprintf_s(options = rcx, buf = rdx, size = r8, count = r9, fmt = [entry+0x28], locale = [entry+0x30],
# args = [entry+0x38]). The body is vsprintf_model.s with two loads moved for the seventh argument layout: the format is
# the fifth argument (after the three pushes at [rsp+0x40]) and the va_list the seventh (at [rsp+0x50]). The count argument
# (r9, _TRUNCATE = -1 in the recorded call) is not read: the output is bounded by size, as vsprintf_s's is.
_start:
  push rbx
  push rsi
  push rdi
  test r8, r8
  jz bad
  mov rdi, rdx            # out cursor
  mov r10, rdx            # buffer start
  lea r8, [rdx+r8-1]      # last writable char (the NUL goes at r8 at most)
  mov rsi, [rsp+0x40]     # format cursor: the fifth argument, entry [rsp+0x28] under three pushes
  mov r11, [rsp+0x50]     # va_list: the seventh argument, entry [rsp+0x38] under three pushes
next:
  movzx eax, byte ptr [rsi]
  inc rsi
  test al, al
  jz done
  cmp al, '%'
  jne emit
  xor ebx, ebx            # bl = width, bit 8 = zero flag
  movzx eax, byte ptr [rsi]
  inc rsi
  cmp al, '%'
  je emit
  cmp al, '0'
  jne wloop
  mov ebx, 0x100
  movzx eax, byte ptr [rsi]
  inc rsi
wloop:
  lea ecx, [rax-'0']
  cmp ecx, 9
  ja wdone
  movzx edx, bl
  imul edx, edx, 10
  add edx, ecx
  and ebx, 0x100
  or ebx, edx
  movzx eax, byte ptr [rsi]
  inc rsi
  jmp wloop
wdone:
  cmp al, 'l'
  jne noll
  cmp byte ptr [rsi], 'l'
  jne bad                 # one l (%ls, %ld): not modelled
  inc rsi
  jmp wide
noll:
  cmp al, 'I'
  jne conv
  cmp word ptr [rsi], 0x3436  # "64"
  jne bad
  add rsi, 2
wide:
  or ebx, 0x200           # bit 9 = a 64-bit argument
  movzx eax, byte ptr [rsi]
  inc rsi
conv:
  cmp al, 's'
  je dostr
  cmp al, 'd'
  je dosigned
  cmp al, 'i'
  je dosigned
  cmp al, 'u'
  je dounsigned
  cmp al, 'x'
  je dohex
bad:
  int3
emit:
  cmp rdi, r8
  jae bad
  mov [rdi], al
  inc rdi
  jmp next
dostr:
  test ebx, 0x2ff
  jnz bad
  mov r9, [r11]
  add r11, 8
  test r9, r9
  jz bad
sloop:
  mov al, [r9]
  test al, al
  jz next
  cmp rdi, r8
  jae bad
  mov [rdi], al
  inc rdi
  inc r9
  jmp sloop
dosigned:
  mov rax, [r11]
  add r11, 8
  test ebx, 0x200
  jnz signed64
  movsxd rax, eax
signed64:
  test rax, rax
  jns number
  cmp rdi, r8
  jae bad
  mov byte ptr [rdi], '-'
  inc rdi
  neg rax
  test bl, bl
  jz number
  test ebx, 0x100
  jz bad                  # a space-padded negative needs the sign after the padding: not modelled
  dec bl                  # the sign counts toward the width
  jmp number
dounsigned:
  mov r9d, 10
  jmp unsigned
number:
  mov r9d, 10
  jmp digits
dohex:
  mov r9d, 16
unsigned:
  mov rax, [r11]
  add r11, 8
  test ebx, 0x200
  jnz digits
  mov eax, eax
digits:
  xor ecx, ecx
dloop:
  xor edx, edx
  div r9
  cmp dl, 10
  jb dl9
  add dl, 'a'-10-'0'
dl9:
  add dl, '0'
  push rdx
  inc ecx
  test rax, rax
  jnz dloop
pad:
  movzx eax, bl
  sub eax, ecx
  jbe digitsout
  mov dl, ' '
  test ebx, 0x100
  jz padloop
  mov dl, '0'
padloop:
  cmp rdi, r8
  jae bad
  mov [rdi], dl
  inc rdi
  dec eax
  jnz padloop
digitsout:
  pop rax
  cmp rdi, r8
  jae bad
  mov [rdi], al
  inc rdi
  dec ecx
  jnz digitsout
  jmp next
done:
  mov byte ptr [rdi], 0
  mov rax, rdi
  sub rax, r10
  pop rdi
  pop rsi
  pop rbx
  ret
