.section .text
.code64
.global cycles,in8,out8,irq_init,wait_input
cycles:
    rdtsc
    shl $32,%rdx
    or %rdx,%rax
    ret
in8:
    mov %edi,%edx
    xor %eax,%eax
    inb %dx,%al
    ret
out8:
    mov %edi,%edx
    mov %esi,%eax
    outb %al,%dx
    ret

// Wake on timer, keyboard or auxiliary port. IRQ handlers acknowledge the PIC only.
// The Roca loop drains the 8042 with interrupts disabled.
irq_init:
    cli
    lea idt(%rip),%rdi
    mov $256,%ecx
1:  lea fault_halt(%rip),%rdx
    cmp $224,%ecx
    ja 4f
    cmp $209,%ecx
    jb 4f
    lea wake(%rip),%rdx
4:  mov %dx,0(%rdi)
    movw $8,2(%rdi)
    movw $0x8e00,4(%rdi)
    mov %rdx,%rax
    shr $16,%rax
    mov %ax,6(%rdi)
    movq $0,8(%rdi)
    add $16,%rdi
    loop 1b
    lidt idtr(%rip)
    mov $0x11,%al
    outb %al,$0x20
    outb %al,$0xa0
    mov $32,%al
    outb %al,$0x21
    mov $40,%al
    outb %al,$0xa1
    mov $4,%al
    outb %al,$0x21
    mov $2,%al
    outb %al,$0xa1
    mov $1,%al
    outb %al,$0x21
    outb %al,$0xa1
    mov $0xf8,%al
    outb %al,$0x21
    mov $0xef,%al
    outb %al,$0xa1
    ret
wait_input:
    inb $0x64,%al
    test $1,%al
    jnz 2f
    sti
    hlt
    cli
2:  ret
fault_halt:
    cli
    mov $0x21,%al
    outb %al,$0xe9
5:  hlt
    jmp 5b
wake:
    push %rax
    mov $0x20,%al
    outb %al,$0xa0
    outb %al,$0x20
    pop %rax
    iretq
.align 8
idtr: .word 4095
      .quad idt
.section .bss
.align 16
idt: .skip 4096
.section .note.GNU-stack,"",@progbits

.section .text
.code64
// Exactly 1280 BGRA pixels. Unaligned, no accesses beyond the row.
.global copy_span
copy_span:
    mov $80,%ecx
1:  movdqu 0(%rsi),%xmm0
    movdqu 16(%rsi),%xmm1
    movdqu 32(%rsi),%xmm2
    movdqu 48(%rsi),%xmm3
    movdqu %xmm0,0(%rdi)
    movdqu %xmm1,16(%rdi)
    movdqu %xmm2,32(%rdi)
    movdqu %xmm3,48(%rdi)
    add $64,%rdi
    add $64,%rsi
    dec %ecx
    jnz 1b
    ret
