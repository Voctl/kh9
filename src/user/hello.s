; tiny ring3 program: write(1, msg) then exit(7).
; flat binary, org 0, only rip-relative addressing is used
; so it runs wherever it gets loaded.
; regenerate the blob with:
;   nasm -f bin src/user/hello.s -o /tmp/hello.bin
;   xxd -i /tmp/hello.bin  (then rename the array, see hello_blob.h)

bits 64
org 0

_start:
    mov rax, 1              ; write
    mov rdi, 1              ; stdout
    lea rsi, [rel msg]
    mov rdx, 17
    int 0x80

    mov rax, 2              ; exit
    mov rdi, 7
    int 0x80

.hang:
    hlt
    jmp .hang

msg: db "hello from ring3", 10
