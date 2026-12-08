default rel

section .data
    number db "0099", 0
    buffer times 20 db 0

section .text
    global _start

; rsi - address of the text, rbx - result
parse:
  mov rbx, 0
  mov rcx, 10

parse_loop:
  movzx rdi, byte [rsi]  ; current character
  cmp rdi, 0             ; zero byte = end of the text
  je parse_end

  sub rdi, '0'           ; '3' -> 3

  mov rax, rbx
  mul rcx                ; rax = rbx * 10 (12 -> 120)
  add rax, rdi           ; 120 + 3 = 123
  mov rbx, rax

  add rsi, 1             ; next character
  jmp parse_loop

parse_end:
  ret

; prints the number in rbx
print:
  mov rax, rbx
  mov rcx, 10
  mov rsi, buffer
  add rsi, 19            ; last byte of the buffer
  mov byte [rsi], 10     ; '\n' at the end

print_loop:
  mov rdx, 0
  div rcx                ; rax = rax / 10, rdx = rax % 10
  add rdx, '0'           ; 3 -> '3'
  dec rsi
  mov [rsi], dl          ; the digits are written from right to left
  cmp rax, 0
  jne print_loop

  mov rdx, buffer
  add rdx, 20
  sub rdx, rsi           ; length = end of buffer - first digit
  mov rax, 1             ; write
  mov rdi, 1             ; stdout
  syscall
  ret

_start:
  mov rsi, number
  call parse

  add rbx, 1

  call print

  mov rax, 60
  mov rdi, 0
  syscall
