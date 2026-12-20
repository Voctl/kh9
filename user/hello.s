; tiny ring3 program: write(1, msg), then open HELLO.TXT, read
; it back to stdout, close, exit(7).
; flat binary, org 0, only rip-relative addressing is used
; so it runs wherever it gets loaded.
; regenerate the blob with:
;   nasm -f bin user/hello.s -o /tmp/hello.bin
;   xxd -i /tmp/hello.bin  (then rename the array, see hello_blob.h)

bits 64
org 0

_start:
    mov rax, 1              ; write
    mov rdi, 1              ; stdout
    lea rsi, [rel msg]
    mov rdx, 17
    int 0x80

    mov rax, 4              ; open
    lea rdi, [rel path]
    int 0x80
    cmp rax, 0
    jl .done
    mov r12, rax            ; fd

    sub rsp, 64             ; buffer on the user stack
.read:
    mov rax, 3              ; read
    mov rdi, r12
    mov rsi, rsp
    mov rdx, 64
    int 0x80
    cmp rax, 0
    jle .close
    mov rdx, rax
    mov rax, 1              ; write
    mov rdi, 1
    mov rsi, rsp
    int 0x80
    jmp .read

.close:
    mov rax, 5              ; close
    mov rdi, r12
    int 0x80

.done:
    mov rax, 2              ; exit
    mov rdi, 7
    int 0x80

.hang:
    hlt
    jmp .hang

msg: db "hello from ring3", 10
path: db "HELLO.TXT", 0
